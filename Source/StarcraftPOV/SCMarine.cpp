#include "SCMarine.h"
#include "SCZergling.h"
#include "SCFirebat.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SCCombatFX.h"
#include "GameFramework/Controller.h"
#include "SCPOVGameMode.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"

ASCMarine::ASCMarine()
{
 PrimaryActorTick.bCanEverTick = true;
 GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
 GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 GetCharacterMovement()->MaxWalkSpeed = 420.f;
 GetCharacterMovement()->JumpZVelocity = 440.f;
 GetCharacterMovement()->AirControl = .3f;
 Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
 Camera->SetupAttachment(GetCapsuleComponent());
 Camera->SetRelativeLocation(FVector(0, 0, 64));
 Camera->bUsePawnControlRotation = true;
 Camera->SetFieldOfView(95.f);
 TacticalCamera=CreateDefaultSubobject<UCameraComponent>(TEXT("TacticalCamera"));
 TacticalCamera->SetupAttachment(GetRootComponent());
 TacticalCamera->SetUsingAbsoluteRotation(true);
 TacticalCamera->SetAutoActivate(false);
 TacticalCamera->SetFieldOfView(60.f);
 Gun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeRifle"));
 Gun->SetupAttachment(Camera);
 Gun->SetRelativeLocation(FVector(49, 20, -21));
 Gun->SetRelativeScale3D(FVector(.50f, .13f, .15f));
 Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Gun->CastShadow = false;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if (Cube.Succeeded()) Gun->SetStaticMesh(Cube.Object);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 // Centimetre-sized camera geometry: broad receiver and armored hands stay below/right of the reticle.
 auto Part = [this](const TCHAR* Name, UStaticMesh* Mesh, FVector Position, FVector Scale, FRotator Rotation)
 {
  UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
  Piece->SetupAttachment(Camera);
  Piece->SetStaticMesh(Mesh);
  Piece->SetRelativeLocation(Position);
  Piece->SetRelativeScale3D(Scale);
  Piece->SetRelativeRotation(Rotation);
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Piece->CastShadow = false;
 };
 Part(TEXT("RifleBarrel"), Cylinder.Object, FVector(80, 20, -19), FVector(.052f, .052f, .30f), FRotator(90, 0, 0));
 Part(TEXT("RifleMuzzleBrake"), Cylinder.Object, FVector(94, 20, -19), FVector(.085f, .085f, .07f), FRotator(90, 0, 0));
 Part(TEXT("RifleFrontShroud"), Cube.Object, FVector(69, 20, -21), FVector(.22f, .11f, .12f), FRotator::ZeroRotator);
 Part(TEXT("RifleStock"), Cube.Object, FVector(17, 21, -22), FVector(.22f, .10f, .12f), FRotator::ZeroRotator);
 Part(TEXT("RifleMagazine"), Cube.Object, FVector(45, 20, -34), FVector(.12f, .095f, .20f), FRotator(-12, 0, 0));
 Part(TEXT("RifleGrip"), Cube.Object, FVector(29, 20, -31), FVector(.08f, .075f, .16f), FRotator(-20, 0, 0));
 Part(TEXT("RifleCarryRail"), Cube.Object, FVector(49, 20, -9), FVector(.29f, .055f, .035f), FRotator::ZeroRotator);
 Part(TEXT("RifleRearSightPost"), Cube.Object, FVector(36, 20, -12), FVector(.035f, .055f, .07f), FRotator::ZeroRotator);
 Part(TEXT("RifleFrontSightPost"), Cube.Object, FVector(62, 20, -12), FVector(.035f, .055f, .07f), FRotator::ZeroRotator);
 Part(TEXT("RifleSightDot"), Cube.Object, FVector(62, 20, -6.5f), FVector(.018f, .025f, .018f), FRotator::ZeroRotator);
 Part(TEXT("RifleSidePlate"), Cube.Object, FVector(50, 27, -21), FVector(.25f, .015f, .08f), FRotator::ZeroRotator);
 Part(TEXT("GloveRight"), Cube.Object, FVector(28, 22, -33), FVector(.14f, .13f, .12f), FRotator(-12, 0, 0));
 Part(TEXT("ArmorRightForearm"), Cube.Object, FVector(10, 28, -40), FVector(.30f, .15f, .14f), FRotator(18, -18, 0));
 Part(TEXT("ArmorRightCuff"), Cube.Object, FVector(23, 24, -35), FVector(.08f, .17f, .15f), FRotator(18, -18, 0));
 Part(TEXT("AccentRightStripe"), Cube.Object, FVector(12, 28, -32), FVector(.11f, .15f, .018f), FRotator(18, -18, 0));
 Part(TEXT("GloveLeft"), Cube.Object, FVector(58, 14, -29), FVector(.15f, .13f, .12f), FRotator(0, 12, 0));
 Part(TEXT("ArmorLeftForearm"), Cube.Object, FVector(39, 6, -36), FVector(.32f, .14f, .13f), FRotator(20, 22, 0));
 Part(TEXT("ArmorLeftCuff"), Cube.Object, FVector(52, 11, -31), FVector(.08f, .16f, .15f), FRotator(20, 22, 0));
 Part(TEXT("AccentLeftStripe"), Cube.Object, FVector(42, 7, -29), FVector(.09f, .14f, .018f), FRotator(20, 22, 0));
}
void ASCMarine::BeginPlay()
{
 Super::BeginPlay();
 TArray<UStaticMeshComponent*> Pieces;
 GetComponents<UStaticMeshComponent>(Pieces);
 UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Prototype.M_Prototype"), nullptr, LOAD_NoWarn | LOAD_Quiet);
 for (UStaticMeshComponent* Piece : Pieces)
 {
  if (Base) Piece->SetMaterial(0, Base);
  FLinearColor Tint(.045f, .065f, .08f);
  const FString Name = Piece->GetName();
  if (Name.StartsWith(TEXT("Armor"))) Tint = FLinearColor(.035f, .14f, .28f);
  else if (Name.StartsWith(TEXT("Accent"))) Tint = FLinearColor(.42f, .045f, .025f);
  else if (Name.StartsWith(TEXT("Glove"))) Tint = FLinearColor(.018f, .022f, .026f);
  else if (Name == TEXT("RifleSightDot")) Tint = FLinearColor(.13f, .75f, .23f);
  if (UMaterialInstanceDynamic* Material = Piece->CreateDynamicMaterialInstance(0))
   Material->SetVectorParameterValue(TEXT("Tint"), Tint);
 }
 // Original rifle is a verified disconnected Marine mesh component; keep armored hands as fallback.
 if (UStaticMesh* OriginalRifle = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/SC2/MarineRifle/MarineRifle.MarineRifle"), nullptr, LOAD_NoWarn | LOAD_Quiet))
 {
  Gun->SetStaticMesh(OriginalRifle);
  Gun->SetMaterial(0, nullptr); // Use the imported mesh's Marine UV material, not the prototype MID.
  Gun->SetRelativeLocation(FVector(49, 20, -25));
  Gun->SetRelativeScale3D(FVector::OneVector);
  Gun->SetRelativeRotation(FRotator::ZeroRotator);
  for (UStaticMeshComponent* Piece : Pieces)
   if (Piece != Gun && Piece->GetName().StartsWith(TEXT("Rifle"))) Piece->SetVisibility(false);
  if (UStaticMesh* OriginalArms = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/SC2/MarineArms/MarineArms.MarineArms"), nullptr, LOAD_NoWarn | LOAD_Quiet))
  {
   UStaticMeshComponent* Gauntlet = NewObject<UStaticMeshComponent>(this, TEXT("OriginalGauntlet"));
   AddInstanceComponent(Gauntlet);
   Gauntlet->SetupAttachment(Gun);
   Gauntlet->SetStaticMesh(OriginalArms);
   Gauntlet->SetRelativeTransform(FTransform::Identity);
   Gauntlet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Gauntlet->CastShadow = false;
   Gauntlet->RegisterComponent();
   for (UStaticMeshComponent* Piece : Pieces)
   {
    const FString Name = Piece->GetName();
    if (Name.StartsWith(TEXT("Armor")) || Name.StartsWith(TEXT("Glove")) || Name.StartsWith(TEXT("Accent"))) Piece->SetVisibility(false);
   }
  }
 }
 GunRest=Gun->GetRelativeLocation();
 CameraRest=Camera->GetRelativeLocation();
 if(USkeletalMesh* Body=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Imported/SC2/Marine/Marine.Marine")))
 {
  const FBoxSphereBounds Bounds=Body->GetBounds();
  const float Scale=184.f/FMath::Max(1.f,2.f*Bounds.BoxExtent.Z);
  GetMesh()->SetSkeletalMesh(Body);
  GetMesh()->SetRelativeScale3D(FVector(Scale));
  GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
  GetMesh()->SetRelativeLocation(FVector(-Bounds.Origin.X*Scale,-Bounds.Origin.Y*Scale,-92.f-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
  GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  BodyIdle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Imported/SC2/Marine/Stand.Stand"));
  BodyWalk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Imported/SC2/Marine/Walk.Walk"));
  BodyAttack=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Imported/SC2/Marine/Attack01.Attack01"));
  BodyDeath=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Imported/SC2/Marine/Death.Death"));
 }
 GetMesh()->SetHiddenInGame(true);
 TacticalCamera->Deactivate();
 InitializeUnits();
}
void ASCMarine::Tick(float Dt)
{
 Super::Tick(Dt);
 Recoil=FMath::FInterpTo(Recoil,0.f,Dt,13.f);
 const bool Falling=GetCharacterMovement()->IsFalling();
 if(bViewWasFalling && !Falling && !bDead) LandingViewTime=.32f;
 bViewWasFalling=Falling;
 StimViewTime=FMath::Max(0.f,StimViewTime-Dt);
 HitViewTime=FMath::Max(0.f,HitViewTime-Dt);
 LandingViewTime=FMath::Max(0.f,LandingViewTime-Dt);
 const float Speed=GetVelocity().Size2D();
 ViewPhase+=Dt*(bSprinting?12.f:8.f);
 FVector Offset=FVector::ZeroVector;
 FRotator Rotation=FRotator::ZeroRotator;
 ViewAnimationState=TEXT("Idle");
 if(Speed>10.f && !Falling)
 {
  const float Weight=FMath::Clamp(Speed/420.f,0.f,1.f);
  Offset=FVector(0,FMath::Sin(ViewPhase)*.7f,FMath::Cos(ViewPhase*2.f)*.45f)*Weight;
  ViewAnimationState=TEXT("Walk");
 }
 if(bSprinting && Speed>10.f) { Offset+=FVector(-4,3,-8); Rotation+=FRotator(-15,8,7); ViewAnimationState=TEXT("Sprint"); }
 if(Falling) { Offset.Z-=2.f; Rotation.Pitch-=4.f; ViewAnimationState=TEXT("Jump"); }
 if(LandingViewTime>0) { const float Pulse=FMath::Sin((1.f-LandingViewTime/.32f)*PI); Offset.Z-=Pulse*4.f; Rotation.Pitch-=Pulse*5.f; ViewAnimationState=TEXT("Land"); }
 if(StimViewTime>0) { const float Pulse=FMath::Sin((1.f-StimViewTime/.65f)*PI); Offset+=FVector(-5,-4,-4)*Pulse; Rotation+=FRotator(-8,-12,-12)*Pulse; ViewAnimationState=TEXT("Stim"); }
 if(bReloading)
 {
  ReloadViewTime+=Dt;
  const float Progress=FMath::Clamp(ReloadViewTime/GetReloadDuration(),0.f,1.f);
  const float Pose=FMath::Sin(Progress*PI);
  Offset+=FVector(-7,-5,-9)*Pose;
  Rotation+=FRotator(-25,-14,-32)*Pose;
  ViewAnimationState=TEXT("Reload");
 }
 if(HitViewTime>0) { const float Pulse=HitViewTime/.25f; Offset.X-=3.f*Pulse; Rotation.Roll+=6.f*Pulse; ViewAnimationState=TEXT("Hit"); }
 if(bDead && !bTopDown)
 {
  DeathViewTime+=Dt;
  const float Fall=FMath::Clamp(DeathViewTime/1.1f,0.f,1.f);
  Offset=FVector(-10,6,-25)*Fall; Rotation=FRotator(-55,15,25)*Fall;
  Camera->SetRelativeLocation(CameraRest+FVector(0,0,-58.f)*Fall);
  Camera->bUsePawnControlRotation=false;
  Camera->SetRelativeRotation(DeathCameraStart+FRotator(-12.f*Fall,0,32.f*Fall));
  ViewAnimationState=TEXT("Death");
 }
 ViewOffset=FMath::VInterpTo(ViewOffset,Offset,Dt,12.f);
 ViewRotation=FMath::RInterpTo(ViewRotation,Rotation,Dt,12.f);
 Gun->SetRelativeLocation(GunRest+ViewOffset+FVector(-Recoil*3.f,0,Recoil*.5f));
 Gun->SetRelativeRotation(ViewRotation+FRotator(Recoil*2.f,0,0));
 if(TacticalCamera->IsActive() && !bDead) Camera->SetWorldRotation(GetControlRotation());
 CameraBlend=FMath::FInterpConstantTo(CameraBlend,bTopDown?1.f:0.f,Dt,2.f);
 const float Blend=FMath::SmoothStep(0.f,1.f,CameraBlend);
 const FRotator TopRotation(-58.f,0,0);
 CameraDistance=FMath::FInterpTo(CameraDistance,TargetCameraDistance,Dt,10.f);
 const FVector TopLocation=GetActorLocation()-TopRotation.Vector()*CameraDistance;
 TacticalCamera->SetWorldLocation(FMath::Lerp(Camera->GetComponentLocation(),TopLocation,Blend));
 TacticalCamera->SetWorldRotation(FQuat::Slerp(Camera->GetComponentQuat(),TopRotation.Quaternion(),Blend));
 TacticalCamera->SetFieldOfView(FMath::Lerp(95.f,60.f,Blend));
 if(!bTopDown && CameraBlend==0.f && TacticalCamera->IsActive()) { TacticalCamera->Deactivate(); Camera->Activate(); }
 AttackPoseTime=FMath::Max(0.f,AttackPoseTime-Dt);
 UAnimSequence* Clip=bDead?BodyDeath.Get():AttackPoseTime>0.f?BodyAttack.Get():Speed>10.f?BodyWalk.Get():BodyIdle.Get();
 if(Clip && Clip!=BodyCurrent) { BodyCurrent=Clip; GetMesh()->PlayAnimation(Clip,!bDead); }
 TickUnits(Dt);
 TickCameraChecks(Dt);
 TickUnitChecks(Dt);
 TickUnitCapture(Dt);
}
bool ASCMarine::CanAct() const
{
 const ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 return !bDead && Mode && Mode->IsRoundActive();
}
void ASCMarine::SetupPlayerInputComponent(UInputComponent* Input)
{
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("MoveForward", this, &ASCMarine::Forward);
 Input->BindAxis("MoveRight", this, &ASCMarine::Right);
 Input->BindAxis("Turn", this, &ASCMarine::Turn);
 Input->BindAxis("LookUp", this, &ASCMarine::Look);
 Input->BindAction("Jump", IE_Pressed, this, &ASCMarine::StartJump);
 Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
 Input->BindAction("Sprint", IE_Pressed, this, &ASCMarine::StartSprint);
 Input->BindAction("Sprint", IE_Released, this, &ASCMarine::StopSprint);
 Input->BindAction("Fire", IE_Pressed, this, &ASCMarine::StartFire);
 Input->BindAction("Fire", IE_Released, this, &ASCMarine::StopFire);
 Input->BindAction("Reload", IE_Pressed, this, &ASCMarine::Reload);
 Input->BindAction("CameraZoomIn", IE_Pressed, this, &ASCMarine::ZoomIn);
 Input->BindAction("CameraZoomOut", IE_Pressed, this, &ASCMarine::ZoomOut);
 Input->BindAction("SelectMarine", IE_Pressed, this, &ASCMarine::SelectMarine);
 Input->BindAction("SelectFirebat", IE_Pressed, this, &ASCMarine::SelectFirebat);
 Input->BindAction("SelectTank", IE_Pressed, this, &ASCMarine::SelectTank);
 Input->BindAction("ToggleCamera", IE_Pressed, this, &ASCMarine::ToggleCamera);
 Input->BindAction("Stim", IE_Pressed, this, &ASCMarine::ActivateStim);
}
void ASCMarine::Forward(float Value) { if (CanAct()) AddMovementInput(bTopDown && UnitType!=2?FVector::ForwardVector:GetActorForwardVector(), Value); }
void ASCMarine::Right(float Value)
{
 if(!CanAct()) return;
 if(UnitType==2) { HullTurnInput=Value; return; }
 AddMovementInput(bTopDown?FVector::RightVector:GetActorRightVector(), Value);
}
void ASCMarine::Turn(float Value) { if (!bDead) AddControllerYawInput(Value); }
void ASCMarine::Look(float Value) { if (!bDead && !bTopDown) AddControllerPitchInput(Value); }
void ASCMarine::StartJump() { if (CanAct() && UnitType!=2) Jump(); }
void ASCMarine::StartSprint() { if (CanAct() && UnitType!=2) { bSprinting = true; UpdateMovementSpeed(); } }
void ASCMarine::StopSprint() { bSprinting = false; UpdateMovementSpeed(); }
void ASCMarine::UpdateMovementSpeed()
{
 GetCharacterMovement()->MaxWalkSpeed = (UnitType==2?330.f:UnitType==1?(bSprinting?450.f:300.f):(bSprinting?650.f:420.f)) * (bStimActive ? 1.5f : 1.f);
}
float ASCMarine::GetStimTimeRemaining() const
{
 return !bDead && bStimActive && GetWorld() ? FMath::Max(0.f, float(StimEndsAt - GetWorld()->GetTimeSeconds())) : 0.f;
}
float ASCMarine::GetStimCooldownRemaining() const
{
 return !bDead && GetWorld() ? FMath::Max(0.f, float(StimReadyAt - GetWorld()->GetTimeSeconds())) : 0.f;
}
void ASCMarine::RefreshFireRate()
{
 if (GetWorldTimerManager().IsTimerActive(FireTimer))
  GetWorldTimerManager().SetTimer(FireTimer, this, &ASCMarine::Fire, GetFireInterval(), true);
}
void ASCMarine::ActivateStim()
{
 if (UnitType==2 || !CanAct() || bStimActive || Health <= 10.f || GetStimCooldownRemaining() > 0.f) return;
 Health -= 10.f;
 bStimActive = true;
 StimViewTime=.65f;
 ViewAnimationState=TEXT("Stim");
 StimEndsAt = GetWorld()->GetTimeSeconds() + 8.0;
 StimReadyAt = GetWorld()->GetTimeSeconds() + 12.0;
 UpdateMovementSpeed();
 RefreshFireRate();
 GetWorldTimerManager().SetTimer(StimTimer, this, &ASCMarine::FinishStim, 8.f, false);
}
void ASCMarine::FinishStim()
{
 bStimActive = false;
 StimEndsAt = 0.0;
 UpdateMovementSpeed();
 RefreshFireRate();
}
void ASCMarine::StartFire()
{
 if (!CanAct() || GetWorldTimerManager().IsTimerActive(FireTimer)) return;
 Fire();
 GetWorldTimerManager().SetTimer(FireTimer, this, &ASCMarine::Fire, GetFireInterval(), true);
}
void ASCMarine::StopFire() { GetWorldTimerManager().ClearTimer(FireTimer); }
void ASCMarine::Fire()
{
 if (!CanAct()) { StopFire(); return; }
 if (bReloading) return;
 if (Ammo <= 0) { Reload(); return; }
 --Ammo;
 Recoil=FMath::Min(Recoil+1.f,2.f);
 AttackPoseTime=.18f;
 FVector Start,Direction;
 GetShot(Start,Direction);
 if(UnitType==1) { FireFlames(Start,Direction); return; }
 if(UnitType==2) { FireCannon(Start,Direction); Reload(); return; }
 const FVector End = Start + Direction * 12000.f;
 FHitResult Hit;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MarineFire), true, this);
 const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
 const FVector Target = bHit ? Hit.ImpactPoint : End;
 const FVector Muzzle=bTopDown?Start+Direction*65.f:Gun->GetComponentLocation()+Direction*30.f;
 DrawDebugLine(GetWorld(), Muzzle, Target, FColor(255, 195, 70), false, .055f, 0, 2.f);
 ASCCombatFX::Emit(GetWorld(),Muzzle,Direction,3);
 if(Controller && !bTopDown) { FRotator R=Controller->GetControlRotation(); R.Pitch=FMath::ClampAngle(R.Pitch+.65f,-85.f,85.f); R.Yaw+=FMath::FRandRange(-.16f,.16f); Controller->SetControlRotation(R); }
 if (bHit)
 {
  DrawDebugPoint(GetWorld(), Target, 8.f, FColor::Orange, false, .15f);
  if (AActor* Victim = Hit.GetActor()) UGameplayStatics::ApplyPointDamage(Victim, 25.f, Direction, Hit, GetController(), this, nullptr);
 }
}
void ASCMarine::Reload()
{
 if (!CanAct() || bReloading || Ammo >= GetMagazineSize() || ReserveAmmo <= 0) return;
 bReloading = true;
 ReloadViewTime=0.f;
 ViewAnimationState=TEXT("Reload");
 GetWorldTimerManager().SetTimer(ReloadTimer, this, &ASCMarine::FinishReload, GetReloadDuration(), false);
}
void ASCMarine::FinishReload()
{
 if (CanAct())
 {
  const int32 Count = FMath::Min(GetMagazineSize() - Ammo, ReserveAmmo);
  Ammo += Count;
  ReserveAmmo -= Count;
 }
 bReloading = false;
}
float ASCMarine::TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer)
{
 if (!CanAct() || Damage <= 0.f) return 0.f;
 const float Applied = FMath::Min(Health, Damage);
 Health -= Applied;
 HitViewTime=.25f;
 ViewAnimationState=TEXT("Hit");
 if (Health <= 0.f)
 {
  DeathCameraStart=GetActorTransform().InverseTransformRotation(Camera->GetComponentQuat()).Rotator();
  bDead = true;
  ViewAnimationState=TEXT("Death");
  StopFire();
  GetWorldTimerManager().ClearTimer(StimTimer);
  bSprinting = false;
  StimReadyAt = 0.0;
  FinishStim();
  GetWorldTimerManager().ClearTimer(ReloadTimer);
  bReloading = false;
  GetCharacterMovement()->DisableMovement();
  if (ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode())) Mode->NotifyPlayerDied();
 }
 return Applied;
}
void ASCMarine::EndPlay(const EEndPlayReason::Type Reason)
{
 GetWorldTimerManager().ClearTimer(FireTimer);
 GetWorldTimerManager().ClearTimer(ReloadTimer);
 GetWorldTimerManager().ClearTimer(StimTimer);
 Super::EndPlay(Reason);
}

void ASCMarine::ZoomCamera(float Steps)
{
 if(!bTopDown || bDead) return;
 TargetCameraDistance=FMath::Clamp(TargetCameraDistance-Steps*160.f,800.f,3600.f);
}
void ASCMarine::ToggleCamera()
{
 if(bDead || !Controller) return;
 bTopDown=!bTopDown;
 FRotator Rotation=Controller->GetControlRotation();
 if(bTopDown) { SavedPitch=Rotation.Pitch; Rotation.Pitch=0.f; }
 else Rotation.Pitch=SavedPitch;
 Controller->SetControlRotation(Rotation);
 // HiddenInGame preserves each imported/fallback part's individual visibility.
 UpdateUnitVisibility();
 Camera->Deactivate(); TacticalCamera->Activate();
 UE_LOG(LogTemp,Display,TEXT("SCPOV_CAMERA %s"),bTopDown?TEXT("TOP_DOWN"):TEXT("FIRST_PERSON"));
}
void ASCMarine::GetShot(FVector& Start,FVector& Direction) const
{
 Start=Camera->GetComponentLocation(); Direction=Camera->GetForwardVector();
 if(!bTopDown) return;
 Start=GetActorLocation()+FVector(0,0,UnitType==2?-25.f:28.f);
 Direction=FRotator(0,GetControlRotation().Yaw,0).Vector();
 float Nearest=12000.f;
 // Only correct elevation: the horizontal ray must intersect the target capsule.
 // Include allies so the existing friendly-fire rules still apply.
 for(TActorIterator<ACharacter> It(GetWorld());It;++It)
 {
  ACharacter* Unit=*It;
  const ASCZergling* Zerg=Cast<ASCZergling>(Unit);
  const ASCFirebat* Ally=Cast<ASCFirebat>(Unit);
  if((!Zerg || Zerg->GetHealth()<=0.f) && (!Ally || Ally->GetHealth()<=0.f)) continue;
  const FVector Delta=Unit->GetActorLocation()-Start;
  const FVector FlatDirection=FRotator(0,GetControlRotation().Yaw,0).Vector();
  const float Along=FVector::DotProduct(Delta,FlatDirection);
  const float Side=FMath::Abs(Delta.X*FlatDirection.Y-Delta.Y*FlatDirection.X);
  if(Along<=0.f || Along>=Nearest || Side>Unit->GetCapsuleComponent()->GetScaledCapsuleRadius()*.95f) continue;
  const FVector Aim=FVector(FlatDirection.X*Along,FlatDirection.Y*Along,Delta.Z).GetSafeNormal();
  FHitResult Hit;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(TacticalAim),true,this);
  if(GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Aim*(Delta.Size()+200.f),ECC_Visibility,Query) && Hit.GetActor()==Unit)
  { Nearest=Along; Direction=Aim; }
 }
}
FVector ASCMarine::GetAimMarker() const
{
 return GetActorLocation()+FRotator(0,GetControlRotation().Yaw,0).Vector()*450.f+FVector(0,0,28);
}
void ASCMarine::TickCameraChecks(float Dt)
{
#if !UE_BUILD_SHIPPING
 if(!FParse::Param(FCommandLine::Get(),TEXT("SCPOVCameraChecks"))) return;
 CameraCheckTime+=Dt;
 APlayerController* PC=Cast<APlayerController>(Controller);
 if(!PC) return;
 auto Check=[&](bool Valid,const TCHAR* Detail)
 {
  if(!Valid) { UE_LOG(LogTemp,Error,TEXT("SCPOV_CAMERA_FAIL %s"),Detail); FPlatformMisc::RequestExitWithStatus(false,1); }
  return Valid;
 };
 auto Key=[&](const FKey& K,EInputEvent E) { PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,E,0)); };
 if(CameraCheckStage==0 && CameraCheckTime>.5f)
 {
  PC->SetControlRotation(FRotator(-17,90,0));
  CameraCheckPosition=GetActorLocation();
  Key(EKeys::V,IE_Pressed); Key(EKeys::V,IE_Released); Key(EKeys::W,IE_Pressed);
  CameraCheckStage=1; CameraCheckTime=0;
 }
 else if(CameraCheckStage==1 && CameraCheckTime>.8f)
 {
  Key(EKeys::W,IE_Released);
  if(!Check(bTopDown && CameraBlend==1.f && TacticalCamera->IsActive() && !GetMesh()->bHiddenInGame && GetMesh()->GetSkeletalMeshAsset() && Gun->bHiddenInGame,TEXT("V must select overhead camera and body"))) return;
  if(!Check(GetActorLocation().X-CameraCheckPosition.X>30.f && FMath::Abs(GetActorLocation().Y-CameraCheckPosition.Y)<20.f,TEXT("W must move screen-up independent of facing"))) return;
  Look(20.f);
  if(!Check(FMath::IsNearlyZero(PC->RotationInput.Pitch),TEXT("overhead vertical mouse input must be ignored"))) return;
  GetCharacterMovement()->StopMovementImmediately();
  PC->SetControlRotation(FRotator::ZeroRotator);
  const FVector OldPosition=GetActorLocation();
  SetActorLocation(OldPosition+FVector(0,0,1800));
  FActorSpawnParameters Spawn; Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  ASCZergling* Target=GetWorld()->SpawnActor<ASCZergling>(GetActorLocation()+FVector(700,0,350),FRotator::ZeroRotator,Spawn);
  if(!Check(Target!=nullptr,TEXT("spawn elevation target"))) return;
  FVector Start,Direction;
  GetShot(Start,Direction);
  if(!Check(Direction.Z>.3f && FMath::Abs(Direction.Y)<.001f,TEXT("aim must correct height without rotating horizontal bearing"))) return;
  const float Before=Target->GetHealth();
  const int32 BeforeAmmo=Ammo;
  Fire();
  if(!Check(Target->GetHealth()==Before-25.f && Ammo==BeforeAmmo-1 && FMath::IsNearlyZero(PC->GetControlRotation().Pitch),TEXT("overhead shot damages elevated target without vertical recoil"))) return;
  Target->SetActorLocation(GetActorLocation()+FVector(700,180,350));
  GetShot(Start,Direction);
  if(!Check(FMath::IsNearlyZero(Direction.Z),TEXT("aim must not acquire horizontally missed target"))) return;
  Target->SetActorLocation(GetActorLocation()+FVector(700,0,350));
  AActor* Wall=GetWorld()->SpawnActor<AActor>();
  UBoxComponent* Box=NewObject<UBoxComponent>(Wall);
  Wall->SetRootComponent(Box); Wall->AddInstanceComponent(Box);
  Box->SetBoxExtent(FVector(30,200,600)); Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
  Box->SetCollisionResponseToAllChannels(ECR_Block); Box->RegisterComponent();
  Wall->SetActorLocation(GetActorLocation()+FVector(350,0,200));
  Fire();
  if(!Check(Target->GetHealth()==Before-25.f,TEXT("cover must block assisted shots"))) return;
  Wall->Destroy(); Target->Destroy(); SetActorLocation(OldPosition);
  FScreenshotRequest::RequestScreenshot(TEXT("camera_top_down.png"),true,false);
  Key(EKeys::MouseScrollUp,IE_Pressed); Key(EKeys::MouseScrollUp,IE_Released);
  CameraCheckStage=2; CameraCheckTime=0;
 }
 else if(CameraCheckStage==2 && CameraCheckTime>.5f)
 {
  if(!Check(TargetCameraDistance==1740.f && CameraDistance<1760.f,TEXT("wheel up must smoothly zoom overhead camera in"))) return;
  ZoomCamera(1000.f);
  if(!Check(TargetCameraDistance==800.f,TEXT("near zoom limit"))) return;
  ZoomCamera(-1000.f);
  if(!Check(TargetCameraDistance==3600.f,TEXT("far zoom limit"))) return;
  TargetCameraDistance=1740.f;
  Key(EKeys::MouseScrollDown,IE_Pressed); Key(EKeys::MouseScrollDown,IE_Released);
  CameraCheckStage=6; CameraCheckTime=0;
 }
 else if(CameraCheckStage==6 && CameraCheckTime>.5f)
 {
  if(!Check(TargetCameraDistance==1900.f && CameraDistance>1880.f,TEXT("wheel down must smoothly zoom out"))) return;
  ZoomIn(); // This distance must survive the FPS round trip.
  Key(EKeys::V,IE_Pressed); Key(EKeys::V,IE_Released);
  CameraCheckStage=3; CameraCheckTime=0;
 }
 else if(CameraCheckStage==3 && CameraCheckTime>.8f)
 {
  if(!Check(!bTopDown && CameraBlend==0.f && Camera->IsActive() && GetMesh()->bHiddenInGame && !Gun->bHiddenInGame && FMath::IsNearlyEqual(FRotator::NormalizeAxis(PC->GetControlRotation().Pitch),-17.f),TEXT("V must restore first person, weapon and saved pitch"))) return;
  FScreenshotRequest::RequestScreenshot(TEXT("camera_first_person.png"),true,false);
  Key(EKeys::MouseScrollUp,IE_Pressed); Key(EKeys::MouseScrollUp,IE_Released);
  CameraCheckStage=4; CameraCheckTime=0;
 }
 else if(CameraCheckStage==4 && CameraCheckTime>.5f)
 {
  if(!Check(TargetCameraDistance==1740.f,TEXT("FPS wheel must not change saved zoom"))) return;
  ToggleCamera();
  if(!Check(TargetCameraDistance==1740.f,TEXT("returning overhead must preserve zoom"))) return;
  UE_LOG(LogTemp,Display,TEXT("SCPOV_CAMERA_PASS toggle movement elevation cover recoil restore wheel limits persistence"));
  FPlatformMisc::RequestExitWithStatus(false,0); CameraCheckStage=5;
 }
 if(CameraCheckTime>15.f) Check(false,TEXT("camera check timeout"));
#endif
}
