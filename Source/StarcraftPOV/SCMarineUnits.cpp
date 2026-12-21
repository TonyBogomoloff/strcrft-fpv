#include "SCMarine.h"
#include "SCZergling.h"
#include "SCFirebat.h"
#include "SCPOVGameMode.h"
#include "SCTankShell.h"
#include "SCCombatFX.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "ProceduralMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void ASCMarine::InitializeUnits()
{
 auto Part=[&](const TCHAR* Name,USceneComponent* Parent,UStaticMesh* Mesh,FVector Position,FVector Scale,FRotator Rotation)
 {
  auto* Piece=NewObject<UStaticMeshComponent>(this,Name); AddInstanceComponent(Piece);
  Piece->SetupAttachment(Parent); Piece->SetStaticMesh(Mesh); Piece->SetRelativeLocation(Position);
  Piece->SetRelativeScale3D(Scale); Piece->SetRelativeRotation(Rotation);
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision); Piece->RegisterComponent(); return Piece;
 };
 // Pivot and muzzle are from the mobile Stand pose export's metadata, in centimetres.
 TurretPivot=FVector(-4.775751f,.112221f,124.930717f);
 TurretMuzzle=FVector(198.215814f,-.157056f,22.895576f);
 TankHull=Part(TEXT("PlayerTankHull"),GetRootComponent(),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Imported/SC2/PlayableTank/TankHull.TankHull")),FVector(0,0,-230),FVector::OneVector,FRotator::ZeroRotator);
 TankTurret=Part(TEXT("PlayerTankTurret"),GetRootComponent(),LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Imported/SC2/PlayableTank/TankTurret.TankTurret")),TurretPivot+FVector(0,0,-230),FVector::OneVector,FRotator::ZeroRotator);
 TankTurret->SetUsingAbsoluteRotation(true);
 FlameView=NewObject<USceneComponent>(this,TEXT("FlameView")); AddInstanceComponent(FlameView);
 FlameView->SetupAttachment(Camera); FlameView->RegisterComponent();
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype"));
 for(int32 Side:{-1,1})
 {
  const FString S=Side<0?TEXT("Left"):TEXT("Right");
  auto* Arm=Part(*(S+TEXT("FlamerArmor")),FlameView,Cube,FVector(50,Side*23,-24),FVector(.4,.13,.16),FRotator(0,Side*3,0));
  auto* Barrel=Part(*(S+TEXT("FlamerBarrel")),FlameView,Cylinder,FVector(76,Side*23,-22),FVector(.08,.08,.28),FRotator(90,0,0));
  if(Base)
  {
   auto* Armor=UMaterialInstanceDynamic::Create(Base,this); Armor->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.6,.11,.015)); Arm->SetMaterial(0,Armor);
   auto* Metal=UMaterialInstanceDynamic::Create(Base,this); Metal->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.04,.04,.05)); Barrel->SetMaterial(0,Metal);
  }
  Arm->SetCastShadow(false); Barrel->SetCastShadow(false);
 }
 FlameJets=NewObject<UProceduralMeshComponent>(this,TEXT("PlayerFlameJets")); AddInstanceComponent(FlameJets);
 FlameJets->SetupAttachment(GetRootComponent()); FlameJets->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 FlameJets->SetCastShadow(false); FlameJets->RegisterComponent();
 FlameJets->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Jet.M_Jet")));
 UpdateUnitVisibility();
}
void ASCMarine::UpdateUnitVisibility()
{
 Camera->SetHiddenInGame(bTopDown || UnitType!=0,true);
 if(FlameView) FlameView->SetHiddenInGame(bTopDown || UnitType!=1,true);
 GetMesh()->SetHiddenInGame(!bTopDown || UnitType==2);
 if(TankHull) TankHull->SetHiddenInGame(UnitType!=2);
 if(TankTurret) TankTurret->SetHiddenInGame(UnitType!=2);
 if(FlameJets) FlameJets->SetVisibility(UnitType==1 && FlameTime>0.f && !bDead);
}
bool ASCMarine::HasUnitSwitchWarning() const { return GetWorld() && GetWorld()->GetTimeSeconds()<UnitSwitchWarningUntil; }
bool ASCMarine::ChangeUnit(int32 Type)
{
 if(Type<0 || Type>2 || Type==UnitType || !CanAct()) return false;
 const float Half=Type==2?230.f:Type==1?110.f:92.f;
 const float Radius=Type==2?230.f:Type==1?50.f:40.f;
 const FVector BasePosition=GetActorLocation()+FVector(0,0,Half-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()+2.f);
 FVector Position=BasePosition;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(UnitChange),false,this);
 // A wider capsule needs a small vertical lift to rest on a slope. Keep X/Y fixed.
 bool Fits=false;
 for(float Lift=0.f;Lift<=GetCharacterMovement()->MaxStepHeight;Lift+=5.f)
 {
  Position=BasePosition+FVector(0,0,Lift);
  if(!GetWorld()->OverlapBlockingTestByProfile(Position,FQuat::Identity,GetCapsuleComponent()->GetCollisionProfileName(),FCollisionShape::MakeCapsule(Radius,Half),Query)) { Fits=true; break; }
 }
 if(!Fits)
 { UnitSwitchWarningUntil=GetWorld()->GetTimeSeconds()+2.5f; return false; }
 USkeletalMesh* Body=nullptr;
 FString Folder;
 if(Type!=2)
 {
  const FString Name=Type==1?TEXT("Firebat"):TEXT("Marine"); Folder=TEXT("/Game/Imported/SC2/")+Name+TEXT("/");
  Body=LoadObject<USkeletalMesh>(nullptr,*(Folder+Name+TEXT(".")+Name));
  if(!Body) return false;
 }
 else if(!TankHull->GetStaticMesh() || !TankTurret->GetStaticMesh()) return false;
 const float Fraction=Health/GetMaxHealth();
 StoredAmmo[UnitType]=Ammo; StoredReserve[UnitType]=ReserveAmmo;
 StopFire(); StopJumping(); GetWorldTimerManager().ClearTimer(ReloadTimer); bReloading=false;
 GetWorldTimerManager().ClearTimer(StimTimer); FinishStim(); bSprinting=false; HullTurnInput=0.f;
 FlameTime=0.f; AttackPoseTime=0.f; Recoil=0.f; CannonKick=0.f;
 UnitType=Type; Health=Fraction*GetMaxHealth(); Ammo=StoredAmmo[Type]; ReserveAmmo=StoredReserve[Type];
 GetCharacterMovement()->StopMovementImmediately(); ConsumeMovementInputVector();
 GetCapsuleComponent()->SetCapsuleSize(Radius,Half);
 SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
 bUseControllerRotationYaw=Type!=2;
 CameraRest=Type==2?FVector(0,0,-10):FVector(0,0,64); Camera->SetRelativeLocation(CameraRest);
 if(Body)
 {
  const FBoxSphereBounds Bounds=Body->GetBounds(); const float Height=Type==1?220.f:184.f;
  const float Scale=Height/FMath::Max(1.f,2.f*Bounds.BoxExtent.Z);
  GetMesh()->SetSkeletalMesh(Body); GetMesh()->SetRelativeScale3D(FVector(Scale));
  GetMesh()->SetRelativeLocation(FVector(-Bounds.Origin.X*Scale,-Bounds.Origin.Y*Scale,-Half-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
  GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
  BodyIdle=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Stand.Stand")));
  BodyWalk=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk.Walk")));
  BodyAttack=LoadObject<UAnimSequence>(nullptr,*(Folder+(Type==0?TEXT("Attack01.Attack01"):TEXT("Attack.Attack"))));
  BodyDeath=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Death.Death")),nullptr,LOAD_NoWarn|LOAD_Quiet); BodyCurrent=nullptr;
 }
 UpdateMovementSpeed(); UpdateUnitVisibility();
 UE_LOG(LogTemp,Display,TEXT("SCPOV_UNIT %s"),GetUnitLabel()); return true;
}
void ASCMarine::TickUnits(float Dt)
{
 if(UnitType==2)
 {
  if(CanAct()) AddActorWorldRotation(FRotator(0,HullTurnInput*80.f*Dt,0));
  HullTurnInput=0.f;
  TankTurret->SetWorldRotation(FRotator(0,GetControlRotation().Yaw,0));
  CannonKick=FMath::FInterpTo(CannonKick,0.f,Dt,7.f);
  TankTurret->SetWorldLocation(GetActorTransform().TransformPosition(TurretPivot+FVector(0,0,-230))-TankTurret->GetForwardVector()*CannonKick);
 }
 FlameTime=FMath::Max(0.f,FlameTime-Dt);
 FlameJets->SetVisibility(UnitType==1 && FlameTime>0.f && !bDead);
 if(UnitType==1 && FlameTime>0.f && !bDead) DrawPlayerFlames();
}
void ASCMarine::FireFlames(const FVector& Start,const FVector& Direction)
{
 FlameTime=.18f;
 const FVector Aim=bTopDown?Direction.GetSafeNormal2D():Direction;
 TArray<TWeakObjectPtr<AActor>> Victims;
 for(TActorIterator<ACharacter> It(GetWorld());It;++It)
 {
  if(*It==this || (!Cast<ASCZergling>(*It) && !Cast<ASCFirebat>(*It))) continue;
  const FVector Delta=It->GetActorLocation()-Start;
  const FVector Test=bTopDown?Delta.GetSafeNormal2D():Delta.GetSafeNormal();
  if(Delta.SizeSquared()>FMath::Square(620.f) || FVector::DotProduct(Aim,Test)<.88f) continue;
  FHitResult Cover; FCollisionQueryParams Query(SCENE_QUERY_STAT(PlayerFlame),false,this);
  if(!GetWorld()->LineTraceSingleByChannel(Cover,Start,It->GetActorLocation(),ECC_Visibility,Query) || Cover.GetActor()==*It) Victims.Add(*It);
 }
 for(auto Victim:Victims) if(Victim.IsValid()) UGameplayStatics::ApplyDamage(Victim.Get(),9.f,Controller,this,nullptr);
}
void ASCMarine::FireCannon(const FVector& Start,const FVector& Direction)
{
 TankTurret->SetWorldRotation(FRotator(0,GetControlRotation().Yaw,0));
 const FVector Muzzle=TankTurret->GetComponentTransform().TransformPosition(TurretMuzzle);
 FHitResult AimHit; FCollisionQueryParams Query(SCENE_QUERY_STAT(CannonAim),false,this);
 const FVector End=Start+Direction*12000.f;
 const bool AimBlocked=GetWorld()->LineTraceSingleByChannel(AimHit,Start,End,ECC_Visibility,Query);
 const FVector Aim=((AimBlocked?AimHit.ImpactPoint:End)-Muzzle).GetSafeNormal();
 FHitResult Obstruction;
 if(GetWorld()->LineTraceSingleByChannel(Obstruction,TankTurret->GetComponentLocation(),Muzzle,ECC_Visibility,Query))
  ASCTankShell::Impact(GetWorld(),Obstruction,Aim,this,Controller);
 else
 {
  FActorSpawnParameters Spawn; Spawn.Owner=this; Spawn.Instigator=this;
  if(auto* Shell=GetWorld()->SpawnActor<ASCTankShell>(Muzzle,Aim.Rotation(),Spawn)) Shell->Launch(Aim,this);
 }
 CannonKick=14.f; ASCCombatFX::Emit(GetWorld(),Muzzle,Aim,5);
}
void ASCMarine::DrawPlayerFlames()
{
 FVector Start,Direction; GetShot(Start,Direction);
 const FVector Side=FRotationMatrix(Direction.Rotation()).GetUnitAxis(EAxis::Y);
 const FVector Up=FRotationMatrix(Direction.Rotation()).GetUnitAxis(EAxis::Z);
 TArray<FVector> Vertices; TArray<int32> Indices; TArray<FColor> Colors;
 const float Time=GetWorld()->GetTimeSeconds();
 for(float Hand:{-1.f,1.f})
 {
  const FVector Origin=bTopDown?Start+Side*Hand*43.f+Direction*55.f:Camera->GetComponentTransform().TransformPosition(FVector(90,Hand*23,-22));
  float Limit=560.f; FHitResult Wall;
  if(GetWorld()->LineTraceSingleByObjectType(Wall,Origin,Origin+Direction*Limit,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this))) Limit=Wall.Distance;
  for(int Ribbon=0;Ribbon<20;++Ribbon)
  {
   const float Phase=Ribbon*12.37f+Hand*4.f;
   const FVector Across=Side*FMath::Cos(Phase)+Up*FMath::Sin(Phase);
   for(int Step=0;Step<=18;++Step)
   {
    const float U=float(Step)/18.f, Wave=Phase+Time*12.f-U*19.f;
    const FVector Center=Origin+Direction*(U*Limit)+Side*(U*25.f*FMath::Sin(Wave))+Up*(U*U*65.f+U*18.f*FMath::Cos(Wave));
    const float Width=(5.f+(bTopDown?38.f:22.f)*FMath::Sin(PI*U))*(1.f-U*.8f);
    for(int K=-1;K<=1;++K)
    {
     Vertices.Add(FlameJets->GetComponentTransform().InverseTransformPosition(Center+Across*(K*Width)));
     Colors.Add(FColor(255,120*(1-U)+12,12*(1-U),K?0:150*(1-U)));
    }
    if(Step) for(int K=0;K<2;++K) { int B=Vertices.Num()-6+K; Indices.Append({B,B+1,B+3,B+1,B+4,B+3}); }
   }
  }
 }
 if(!FlameJets->GetNumSections()) FlameJets->CreateMeshSection(0,Vertices,Indices,{},{},Colors,{},false);
 else FlameJets->UpdateMeshSection(0,Vertices,{},{},Colors,{});
}
void ASCMarine::TickUnitChecks(float Dt)
{
#if !UE_BUILD_SHIPPING
 if(!FParse::Param(FCommandLine::Get(),TEXT("SCPOVUnitChecks"))) return;
 UnitCheckTime+=Dt;
 auto* PC=Cast<APlayerController>(Controller); if(!PC) return;
 auto Check=[&](bool Valid,const TCHAR* Why)
 {
  if(!Valid) { UE_LOG(LogTemp,Error,TEXT("SCPOV_UNIT_FAIL %s"),Why); FPlatformMisc::RequestExitWithStatus(false,1); }
  return Valid;
 };
 auto Key=[&](const FKey& K,EInputEvent E) { PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,E,0)); };
 auto Press=[&](const FKey& K) { Key(K,IE_Pressed); Key(K,IE_Released); };
 auto Target=[&](FVector Offset)
 {
  FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Z=GetWorld()->SpawnActor<ASCZergling>(GetActorLocation()+Offset,FRotator::ZeroRotator,Spawn);
  Z->GetCharacterMovement()->DisableMovement(); Z->SetActorTickEnabled(false); return Z;
 };
 auto Wall=[&](FVector Offset)
 {
  auto* A=GetWorld()->SpawnActor<AActor>(); auto* Box=NewObject<UBoxComponent>(A);
  A->SetRootComponent(Box); A->AddInstanceComponent(Box); Box->SetBoxExtent(FVector(35,180,300));
  Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Box->SetCollisionResponseToAllChannels(ECR_Block); Box->RegisterComponent();
  A->SetActorLocation(GetActorLocation()+Offset); return A;
 };
 if(UnitCheckStage==0 && UnitCheckTime>.5f)
 {
  for(TActorIterator<ASCFirebat> It(GetWorld());It;++It) { It->SetActorTickEnabled(false); It->GetCharacterMovement()->DisableMovement(); }
  UGameplayStatics::ApplyDamage(this,10.f,PC,this,nullptr);
  Fire(); Reload(); // Switching must cancel reload without restoring the spent round.
  UnitCheckPosition=GetActorLocation(); Press(EKeys::Two);
  UnitCheckStage=1; UnitCheckTime=0;
 }
 else if(UnitCheckStage==1 && UnitCheckTime>.3f)
 {
  if(!Check(UnitType==1 && FMath::IsNearlyEqual(Health,216.f) && Ammo==100 && !bReloading && FVector::Dist2D(UnitCheckPosition,GetActorLocation())<1.f,TEXT("2 selects firebat in place, preserving health fraction and stopping reload"))) return;
  if(!Check(GetMesh()->GetSkeletalMeshAsset() && GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("Firebat"),TEXT("firebat mesh"))) return;
  ToggleCamera();
  const FVector Ground=GetActorLocation(); GetCharacterMovement()->DisableMovement(); SetActorLocation(FVector(0,0,4000));
  PC->SetControlRotation(FRotator::ZeroRotator);
  ASCZergling* Front=Target(FVector(350,0,28)); ASCZergling* Side=Target(FVector(350,350,28)); ASCZergling* Far=Target(FVector(900,0,28));
  Fire();
  if(!Check(Front->GetHealth()==66.f && Side->GetHealth()==75.f && Far->GetHealth()==75.f && Ammo==99,TEXT("flame cone, range and fuel"))) return;
  auto* Cover=Wall(FVector(170,0,28)); Fire();
  if(!Check(Front->GetHealth()==66.f && Ammo==98,TEXT("flames cannot damage through cover"))) return;
  Cover->Destroy(); Front->Destroy(); Side->Destroy(); Far->Destroy();
  SetActorLocation(Ground); GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  Press(EKeys::Three); UnitCheckStage=2; UnitCheckTime=0;
 }
 else if(UnitCheckStage==2 && UnitCheckTime>.4f)
 {
  if(!Check(UnitType==2 && FMath::IsNearlyEqual(Health,450.f) && Ammo==1 && !TankHull->bHiddenInGame && !TankTurret->bHiddenInGame,TEXT("3 selects tank with hull and turret"))) return;
  UnitCheckYaw=GetActorRotation().Yaw;
  PC->SetControlRotation(FRotator(0,UnitCheckYaw+90.f,0));
  UnitCheckStage=3; UnitCheckTime=0;
 }
 else if(UnitCheckStage==3 && UnitCheckTime>.3f)
 {
  if(!Check(FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,UnitCheckYaw))<.1f && FMath::Abs(FMath::FindDeltaAngleDegrees(TankTurret->GetComponentRotation().Yaw,UnitCheckYaw+90.f))<.1f,TEXT("turret rotates independently of hull"))) return;
  UnitCheckPosition=GetActorLocation(); Key(EKeys::W,IE_Pressed); Key(EKeys::D,IE_Pressed);
  UnitCheckStage=4; UnitCheckTime=0;
 }
 else if(UnitCheckStage==4 && UnitCheckTime>.6f)
 {
  Key(EKeys::W,IE_Released); Key(EKeys::D,IE_Released);
  if(!Check(FVector::Dist2D(UnitCheckPosition,GetActorLocation())>50.f && FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw,UnitCheckYaw))>20.f && FMath::Abs(FMath::FindDeltaAngleDegrees(TankTurret->GetComponentRotation().Yaw,UnitCheckYaw+90.f))<.1f,TEXT("W/D drive and steer hull without dragging turret"))) return;
  UnitCheckPosition=GetActorLocation();
  GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
  SetActorLocation(FVector(0,0,4000)); SetActorRotation(FRotator::ZeroRotator); PC->SetControlRotation(FRotator::ZeroRotator);
  TickUnits(0.f);
  UnitCheckTarget=Target(FVector(900,0,-25)); UnitCheckTarget->SetSpecies(2); UnitCheckTarget->SetActorLocation(GetActorLocation()+FVector(900,0,-25));
  Fire(); UnitCheckStage=5; UnitCheckTime=0;
 }
 else if(UnitCheckStage==5 && UnitCheckTime>1.f)
 {
  if(!Check(UnitCheckTarget.IsValid() && FMath::IsNearlyEqual(UnitCheckTarget->GetHealth(),490.f) && Ammo==0 && bReloading,TEXT("cannon projectile hits once and starts loading"))) return;
  UnitCheckStage=6; UnitCheckTime=0;
 }
 else if(UnitCheckStage==6 && UnitCheckTime>1.1f)
 {
  if(!Check(Ammo==1 && ReserveAmmo==39 && !bReloading,TEXT("cannon loads exactly one shell"))) return;
  auto* Cover=Wall(FVector(400,0,0)); Cover->SetLifeSpan(1.2f);
  UnitCheckGuardedTarget=Target(FVector(500,0,-25)); Fire();
  UnitCheckStage=7; UnitCheckTime=0;
 }
 else if(UnitCheckStage==7 && UnitCheckTime>1.3f)
 {
  if(!Check(UnitCheckTarget.IsValid() && UnitCheckTarget->GetHealth()==490.f,TEXT("shell and blast blocked by wall"))) return;
  if(!Check(UnitCheckGuardedTarget.IsValid() && UnitCheckGuardedTarget->GetHealth()==75.f,TEXT("nearby target behind wall must be protected from blast damage"))) return;
  UnitCheckGuardedTarget->Destroy(); UnitCheckTarget->Destroy(); SetActorLocation(UnitCheckPosition); GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  Press(EKeys::One); UnitCheckStage=8; UnitCheckTime=0;
 }
 else if(UnitCheckStage==8 && UnitCheckTime>.4f)
 {
  if(!Check(UnitType==0 && FMath::IsNearlyEqual(Health,90.f) && Ammo==29 && ReserveAmmo==900 && bTopDown,TEXT("1 restores marine ammo, health, camera; cancelled reload stays cancelled"))) return;
  auto* Cover=Wall(FVector(170,0,0));
  if(!Check(!ChangeUnit(2) && UnitType==0,TEXT("tank cannot materialize inside cover"))) return;
  Cover->Destroy(); Press(EKeys::Two); UnitCheckStage=9; UnitCheckTime=0;
 }
 else if(UnitCheckStage==9 && UnitCheckTime>.4f)
 {
  if(!Check(UnitType==1 && Ammo==98 && FMath::IsNearlyEqual(Health,216.f),TEXT("firebat fuel and damage persist"))) return;
  ToggleCamera();
  if(!Check(!FlameView->bHiddenInGame && Gun->bHiddenInGame && GetMesh()->bHiddenInGame,TEXT("firebat FPS uses flamethrowers instead of rifle"))) return;
  ToggleCamera();
  if(!Check(ChangeUnit(2),TEXT("tank selected for enemy contact check"))) return;
  UnitCheckTarget=Target(FVector(300,0,-186));
  UnitCheckTarget->GetCharacterMovement()->SetMovementMode(MOVE_Walking); UnitCheckTarget->SetActorTickEnabled(true);
  UnitCheckStage=10; UnitCheckTime=0;
 }
 else if(UnitCheckStage==10 && UnitCheckTime>3.f)
 {
  if(!Check(Health<450.f,TEXT("melee enemies must reach and damage the larger tank capsule"))) return;
  UE_LOG(LogTemp,Display,TEXT("SCPOV_UNIT_PASS keys_123 health ammo flames cover driving turret shell reload clearance enemy_damage"));
  FPlatformMisc::RequestExitWithStatus(false,0); UnitCheckStage=11;
 }
 if(UnitCheckTime>15.f) Check(false,TEXT("unit checks timeout"));
#endif
}
void ASCMarine::TickUnitCapture(float Dt)
{
#if !UE_BUILD_SHIPPING
 if(!FParse::Param(FCommandLine::Get(),TEXT("SCPOVUnitCapture"))) return;
 UnitCheckTime+=Dt;
 auto* PC=Cast<APlayerController>(Controller); if(!PC) return;
 auto Capture=[&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(Name,true,false); UE_LOG(LogTemp,Display,TEXT("SCPOV_UNIT_CAPTURE %s"),Name); };
 auto Next=[&]() { ++UnitCheckStage; UnitCheckTime=0.f; };
 if(UnitCheckStage==0 && UnitCheckTime>1.f)
 {
  ToggleCamera(); PC->SetControlRotation(FRotator(0,0,0)); TargetCameraDistance=2800.f; Next();
 }
 else if(UnitCheckStage==1 && UnitCheckTime>.8f) { Capture(TEXT("units_marine_far.png")); Next(); }
 else if(UnitCheckStage==2 && UnitCheckTime>.3f) { TargetCameraDistance=1200.f; Next(); }
 else if(UnitCheckStage==3 && UnitCheckTime>.8f) { Capture(TEXT("units_marine_near.png")); Next(); }
 else if(UnitCheckStage==4 && UnitCheckTime>.3f)
 {
  if(!ChangeUnit(1)) { UE_LOG(LogTemp,Error,TEXT("SCPOV_UNIT_CAPTURE_FAIL firebat")); FPlatformMisc::RequestExitWithStatus(false,1); return; }
  TargetCameraDistance=1900.f;
  StartFire(); Next();
 }
 else if(UnitCheckStage==5 && UnitCheckTime>.4f) { Capture(TEXT("units_firebat_flames.png")); Next(); }
 else if(UnitCheckStage==6 && UnitCheckTime>.3f)
 {
  StopFire();
  if(!ChangeUnit(2)) { UE_LOG(LogTemp,Error,TEXT("SCPOV_UNIT_CAPTURE_FAIL tank")); FPlatformMisc::RequestExitWithStatus(false,1); return; }
  TargetCameraDistance=2100.f; SetActorRotation(FRotator(0,15,0)); PC->SetControlRotation(FRotator(0,-35,0)); Next();
 }
 else if(UnitCheckStage==7 && UnitCheckTime>.5f) { Fire(); Next(); }
 else if(UnitCheckStage==8 && UnitCheckTime>.12f) { Capture(TEXT("units_tank_turret.png")); Next(); }
 else if(UnitCheckStage==9 && UnitCheckTime>.3f) { ToggleCamera(); Next(); }
 else if(UnitCheckStage==10 && UnitCheckTime>.8f) { Capture(TEXT("units_tank_first_person.png")); Next(); }
 else if(UnitCheckStage==11 && UnitCheckTime>.3f)
 {
  ChangeUnit(1); PC->SetControlRotation(FRotator(-7,0,0)); StartFire(); Next();
 }
 else if(UnitCheckStage==12 && UnitCheckTime>.3f) { Capture(TEXT("units_firebat_first_person.png")); Next(); }
 else if(UnitCheckStage==13 && UnitCheckTime>.3f)
 {
  StopFire(); UE_LOG(LogTemp,Display,TEXT("SCPOV_UNIT_CAPTURE_COMPLETE")); FPlatformMisc::RequestExitWithStatus(false,0); Next();
 }
 if(UnitCheckTime>10.f) FPlatformMisc::RequestExitWithStatus(false,1);
#endif
}
