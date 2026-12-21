#include "SCFirebat.h"
#include "SCMarine.h"
#include "ProceduralMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "SCCombatFX.h"
#include "SCPOVGameMode.h"
#include "SCZergling.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASCFirebat::ASCFirebat()
{
 PrimaryActorTick.bCanEverTick=true;
 GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 GetCapsuleComponent()->InitCapsuleSize(48.f,96.f);
 GetCharacterMovement()->MaxWalkSpeed=0.f;
 bUseControllerRotationYaw=false;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto Piece=[&](const TCHAR* Name,const FVector& Location,const FVector& Scale,UStaticMesh* Mesh)
 {
  UStaticMeshComponent* Component=CreateDefaultSubobject<UStaticMeshComponent>(Name);
  Component->SetupAttachment(GetRootComponent());
  Component->SetStaticMesh(Mesh);
  Component->SetRelativeLocation(Location);
  Component->SetRelativeScale3D(Scale);
  Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Armor.Add(Component);
  return Component;
 };
 Piece(TEXT("Torso"),FVector(0,0,-5),FVector(.85f,.95f,1.15f),Sphere.Object);
 Piece(TEXT("Helmet"),FVector(6,0,66),FVector(.48f,.48f,.48f),Sphere.Object);
 Piece(TEXT("FuelTank"),FVector(-43,0,18),FVector(.45f,.8f,.9f),Cube.Object);
 Piece(TEXT("LeftBoot"),FVector(5,-25,-72),FVector(.55f,.34f,.45f),Cube.Object);
 Piece(TEXT("RightBoot"),FVector(5,25,-72),FVector(.55f,.34f,.45f),Cube.Object);
 Piece(TEXT("LeftGauntlet"),FVector(30,-52,8),FVector(.9f,.38f,.4f),Cube.Object);
 Piece(TEXT("RightGauntlet"),FVector(30,52,8),FVector(.9f,.38f,.4f),Cube.Object);
 Jet=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Jet"));
 Jet->SetupAttachment(GetRootComponent());
 Jet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Jet->SetCastShadow(false);
 GetCharacterMovement()->bRunPhysicsWithNoController=true;
}
void ASCFirebat::BeginPlay()
{
 Super::BeginPlay();
 if(UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype")))
 {
  UMaterialInstanceDynamic* Suit=UMaterialInstanceDynamic::Create(Material,this);
  Suit->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.62f,.16f,.025f));
  Suit->SetScalarParameterValue(TEXT("Glow"),.08f);
  for(UStaticMeshComponent* Piece:Armor) if(Piece) Piece->SetMaterial(0,Suit);
 }
 Home=GetActorLocation();
 GetCharacterMovement()->MaxWalkSpeed=Rifle?350.f:190.f;
 if(Rifle) Health=125;
 Jet->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Jet.M_Jet")));
 const FString Unit=Rifle?TEXT("Marine"):TEXT("Firebat");
 const FString Folder=TEXT("/Game/Imported/SC2/")+Unit+TEXT("/");
 Walk=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk.Walk")));
 if(USkeletalMesh* Original=LoadObject<USkeletalMesh>(nullptr,*(Folder+Unit+TEXT(".")+Unit)))
 {
  const FBoxSphereBounds Bounds=Original->GetBounds();
  const float Scale=190.f/FMath::Max(1.f,2.f*Bounds.BoxExtent.Z);
  GetMesh()->SetSkeletalMesh(Original);
  GetMesh()->SetRelativeScale3D(FVector(Scale));
  GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
  GetMesh()->SetRelativeLocation(FVector(-Bounds.Origin.X*Scale,-Bounds.Origin.Y*Scale,-96.f-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
  GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  GetMesh()->SetVisibility(true);
  StandAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Stand.Stand")));
  AttackAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Attack.Attack")));
  for(UStaticMeshComponent* Piece:Armor) if(Piece) Piece->SetVisibility(false);
  auto Optional=[&](const TCHAR* Name) { return LoadObject<UAnimSequence>(nullptr,*(Folder+Name+TEXT(".")+Name),nullptr,LOAD_NoWarn|LOAD_Quiet); };
  // Marine's base Attack is a long sustained sequence; short Attack01 is the authored burst.
  if(Rifle && Optional(TEXT("Attack01"))) AttackVariants.Add(Optional(TEXT("Attack01")));
  else if(AttackAnimation) AttackVariants.Add(AttackAnimation);
  if(!Rifle) if(UAnimSequence* Variant=Optional(TEXT("Attack01"))) AttackVariants.Add(Variant);
  if(UAnimSequence* Variant=Optional(TEXT("Attack02"))) AttackVariants.Add(Variant);
  FidgetAnimation=Optional(TEXT("Fidget")); DeathAnimation=Optional(TEXT("Death"));
  if(Rifle) VictoryAnimation=Optional(TEXT("StandVictory"));
  PlayVisual(TEXT("Idle"),StandAnimation,true);
  UE_LOG(LogTemp,Display,TEXT("SCPOV_ASSET_FIREBAT_ORIGINAL scale=%.3f"),Scale);
 }
 UE_LOG(LogTemp,Display,TEXT("SCPOV_FIREBAT_READY"));
}
void ASCFirebat::PlayVisual(FName State,UAnimSequence* Clip,bool bLoop,float Duration)
{
 if(AnimationState==State && CurrentAnimation==Clip) return;
 AnimationState=State; CurrentAnimation=Clip;
 if(!Clip) return;
 GetMesh()->bPauseAnims=false; GetMesh()->SetComponentTickEnabled(true);
 GetMesh()->PlayAnimation(Clip,bLoop);
 if(UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance())
  Instance->SetPlayRate(Duration>0.f?Clip->GetPlayLength()/Duration:1.f);
}
void ASCFirebat::UpdateLocomotion(float DeltaSeconds)
{
 if(AttackDuration>0.f) return;
 if(GetVelocity().Size2D()>15.f)
 {
  IdleTime=0; FidgetRemaining=0; PlayVisual(TEXT("Walk"),Walk,true); return;
 }
 IdleTime+=DeltaSeconds;
 if(FidgetRemaining>0.f)
 {
  FidgetRemaining=FMath::Max(0.f,FidgetRemaining-DeltaSeconds);
  if(FidgetRemaining>0.f) return;
  IdleTime=0; PlayVisual(TEXT("Idle"),StandAnimation,true); return;
 }
 if(FidgetAnimation && IdleTime>2.f)
 {
  IdleTime=0; FidgetRemaining=FMath::Clamp(FidgetAnimation->GetPlayLength(),.1f,3.f);
  PlayVisual(TEXT("Fidget"),FidgetAnimation,false,FidgetRemaining);
 }
 else PlayVisual(TEXT("Idle"),StandAnimation,true);
}
void ASCFirebat::BeginAttack(ASCZergling* Target)
{
 AttackTarget=Target; AttackElapsed=0; BurstShot=0; PulseCooldown=0;
 UAnimSequence* Clip=AttackVariants.Num()?AttackVariants[AttackVariantIndex++%AttackVariants.Num()].Get():AttackAnimation.Get();
 AttackDuration=Clip?FMath::Clamp(Clip->GetPlayLength(),.35f,2.5f):(Rifle?.57f:1.f);
 IdleTime=0; FidgetRemaining=0;
 PlayVisual(TEXT("Attack"),Clip,false,AttackDuration);
}
void ASCFirebat::TickAttack(float DeltaSeconds)
{
 if(AttackDuration<=0.f) return;
 AttackElapsed+=DeltaSeconds;
 const float Phase=AttackElapsed/AttackDuration;
 ASCZergling* Target=AttackTarget.Get();
 if(Target && !Target->IsDying())
 {
  const FVector Start=GetActorLocation()+FVector(0,0,28),End=Target->GetActorLocation();
  const FVector Aim=(End-Start).GetSafeNormal();
  const bool Facing=FVector::DotProduct(Aim.GetSafeNormal2D(),GetActorForwardVector())>.9f;
  if(Rifle)
  {
   // Three rounds in the authored burst; no invented animation-notify assets.
   while(BurstShot<3 && !Target->IsDying() && Phase>=.25f+.2f*BurstShot)
   {
    ++BurstShot;
    FHitResult Hit;
    if(Facing && FVector::DistSquared(Start,End)<=FMath::Square(2400.f) &&
       GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)) && Hit.GetActor()==Target)
    {
     ++AttackEventCount;
     const FVector Muzzle=Start+Aim*80.f;
     ASCCombatFX::Emit(GetWorld(),Muzzle,Aim,3);
     DrawDebugLine(GetWorld(),Muzzle,Hit.ImpactPoint,FColor(255,195,70),false,.05f,0,1.3f);
     UGameplayStatics::ApplyPointDamage(Target,15.f,Aim,Hit,nullptr,this,nullptr);
    }
   }
  }
  else if(Facing && Phase>=.2f && Phase<=.8f && PulseCooldown<=0.f)
  {
   FireCone(); ++AttackEventCount; PulseCooldown=.25f;
  }
 }
 if(Phase>=1.f)
 {
  AttackDuration=0; AttackTarget.Reset();
  PlayVisual(TEXT("Idle"),StandAnimation,true);
 }
}
void ASCFirebat::StartDeathAnimation()
{
 UAnimSequence* Clip=DeathAnimation;
 if(Rifle)
 {
  const FString Folder=TEXT("/Game/Imported/SC2/MarineDeath/");
  USkeletalMesh* DeathMesh=LoadObject<USkeletalMesh>(nullptr,*(Folder+TEXT("MarineDeath.MarineDeath")),nullptr,LOAD_NoWarn|LOAD_Quiet);
  TArray<UAnimSequence*> CompatibleDeaths;
  if(DeathMesh) for(int32 Variant=0;Variant<=5;++Variant)
  {
   const FString Name=Variant==0?TEXT("Death"):FString::Printf(TEXT("Death%02d"),Variant);
   UAnimSequence* Candidate=LoadObject<UAnimSequence>(nullptr,*(Folder+Name+TEXT(".")+Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(Candidate && Candidate->GetSkeleton()==DeathMesh->GetSkeleton()) CompatibleDeaths.Add(Candidate);
  }
  UAnimSequence* DeathClip=CompatibleDeaths.Num()?CompatibleDeaths[FMath::RandRange(0,CompatibleDeaths.Num()-1)]:nullptr;
  if(DeathMesh && DeathClip && DeathClip->GetSkeleton()==DeathMesh->GetSkeleton()) { GetMesh()->SetSkeletalMesh(DeathMesh); Clip=DeathClip; }
 }
 bOriginalDeath=Clip && GetMesh()->GetSkeletalMeshAsset() && Clip->GetSkeleton()==GetMesh()->GetSkeletalMeshAsset()->GetSkeleton();
 DeathPoseTime=bOriginalDeath?FMath::Min(3.f,Clip->GetPlayLength()):0.f;
 DeathDuration=bOriginalDeath?FMath::Clamp(DeathPoseTime,.1f,6.f):1.f;
 PlayVisual(TEXT("Death"),bOriginalDeath?Clip:nullptr,false);
 if(bOriginalDeath) if(UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance()) Instance->SetPlayRate(DeathPoseTime/DeathDuration);
 if(!bOriginalDeath) GetMesh()->bPauseAnims=true;
 SetLifeSpan(FMath::Max(30.f,DeathDuration+20.f));
}
void ASCFirebat::SetFlamesVisible(bool bVisible)
{
 Jet->SetVisibility(bVisible);
}
void ASCFirebat::FireCone()
{
 const FVector Origin=GetActorLocation()+FVector(0,0,8);
 const FVector Forward=GetActorForwardVector();
 TArray<TWeakObjectPtr<ASCZergling>> Victims;
 // Collect before damage, because death may destroy actors during iteration.
 for(TActorIterator<ASCZergling> It(GetWorld());It;++It)
 {
  if(It->GetHealth()<=0.f) continue;
  const FVector ToEnemy=It->GetActorLocation()-Origin;
  if(ToEnemy.SizeSquared()>FMath::Square(700.f) || FVector::DotProduct(Forward,ToEnemy.GetSafeNormal())<.72f) continue;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(FirebatFlame),false,this);
  FHitResult Hit;
  const bool bBlocked=GetWorld()->LineTraceSingleByChannel(Hit,Origin,It->GetActorLocation(),ECC_Visibility,Query);
  if(!bBlocked || Hit.GetActor()==*It) Victims.Add(*It);
 }
 for(const TWeakObjectPtr<ASCZergling>& Victim:Victims)
  if(Victim.IsValid()) UGameplayStatics::ApplyDamage(Victim.Get(),14.f,GetController(),this,UDamageType::StaticClass());
 FlameTime=.28f;
 SetFlamesVisible(true);
}
void ASCFirebat::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 ASCPOVGameMode* GM=Cast<ASCPOVGameMode>(UGameplayStatics::GetGameMode(this));
 if(Health<=0)
 {
  DeathTime+=DeltaSeconds;
  if(!bOriginalDeath)
  {
   const float T=FMath::SmoothStep(0.f,1.f,FMath::Clamp(DeathTime/.9f,0.f,1.f));
   GetMesh()->SetRelativeRotation(DeathMeshRotation+FRotator(-85.f*T,0,0));
   GetMesh()->SetRelativeLocation(DeathMeshLocation+FVector(-25.f*T,0,-12.f*T));
  }
  if(DeathTime>=DeathDuration)
  {
   if(CurrentAnimation)
   {
    GetMesh()->SetPosition(DeathPoseTime,false);
    GetMesh()->TickAnimation(0.f,false);
    GetMesh()->RefreshBoneTransforms();
   }
   GetMesh()->bPauseAnims=true; AnimationState=TEXT("Corpse");
   GetMesh()->SetComponentTickEnabled(false); SetActorTickEnabled(false);
  }
  return;
 }
 if(!GM || !GM->IsRoundActive())
 {
  SetFlamesVisible(false); FlameTime=0; AttackDuration=0; AttackTarget.Reset();
  GetCharacterMovement()->StopMovementImmediately(); ConsumeMovementInputVector();
  if(GM && GM->GetRoundState()==2 && Rifle && VictoryAnimation && !bVictoryPlayed)
  {
   bVictoryPlayed=true; VictoryRemaining=FMath::Max(.1f,VictoryAnimation->GetPlayLength());
   PlayVisual(TEXT("Victory"),VictoryAnimation,false); return;
  }
  if(VictoryRemaining>0.f)
  {
   VictoryRemaining=FMath::Max(0.f,VictoryRemaining-DeltaSeconds);
   if(VictoryRemaining>0.f) return;
  }
  PlayVisual(TEXT("Idle"),StandAnimation,true); return;
 }
 PulseCooldown-=DeltaSeconds;
 FlameTime-=DeltaSeconds;
 if(FlameTime<=0) SetFlamesVisible(false);
 if(FlameTime>0) DrawJet();
 ASCZergling* Nearest=nullptr;
 float BestDistance=FMath::Square(Rifle?2300.f:950.f);
 for(TActorIterator<ASCZergling> It(GetWorld());It;++It)
 {
  if(It->GetHealth()<=0.f) continue;
  const float Distance=FVector::DistSquared(GetActorLocation(),It->GetActorLocation());
  FHitResult H;
  if(GetWorld()->LineTraceSingleByChannel(H,GetActorLocation(),It->GetActorLocation(),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)) && H.GetActor()!=*It) continue;
  if(Distance<BestDistance) { BestDistance=Distance; Nearest=*It; }
 }
 const float Range=Rifle?2300.f:700.f;
 const bool Engage=Nearest && BestDistance<=Range*Range;
 const float Side=Home.Y<0?-1.f:1.f;
 const FVector Route[]={FVector(700,0,0),FVector(700,Side*480,0),FVector(0,Side*480,0),FVector::ZeroVector};
 FVector Goal=Home+Route[Waypoint];
 PatrolTime+=DeltaSeconds;
 PatrolPause=FMath::Max(0.f,PatrolPause-DeltaSeconds);
 if(PatrolPause<=0.f && (FVector::Dist2D(Goal,GetActorLocation())<90 || PatrolTime>5))
 {
  Waypoint=(Waypoint+1)%4; PatrolTime=0; PatrolPause=3.5f; Goal=Home+Route[Waypoint];
 }
 const FVector Aim=((Nearest?Nearest->GetActorLocation():Goal)-GetActorLocation()).GetSafeNormal2D();
 SetActorRotation(FMath::RInterpTo(GetActorRotation(),Aim.Rotation(),DeltaSeconds,9.f));
 if(!Engage && PatrolPause<=0.f) AddMovementInput(Aim,1,true);
 else if(Engage && Rifle) AddMovementInput((Goal-GetActorLocation()).GetSafeNormal2D(),.55f,true);
 else GetCharacterMovement()->StopMovementImmediately();
 TickAttack(DeltaSeconds);
 if(AttackDuration<=0.f && Engage && FVector::DotProduct(Aim,GetActorForwardVector())>.93f) BeginAttack(Nearest);
 UpdateLocomotion(DeltaSeconds);
}
float ASCFirebat::TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer)
{
 ASCPOVGameMode* GM=Cast<ASCPOVGameMode>(UGameplayStatics::GetGameMode(this));
 if(Health<=0 || Damage<=0 || !GM || !GM->IsRoundActive() || !Causer || (!Causer->IsA<ASCZergling>() && !Causer->IsA<ASCMarine>())) return 0;
 const float Applied=FMath::Min(Health,Damage);
 Health-=Applied;
 if(Health<=0)
 {
  SetFlamesVisible(false); FlameTime=0;
  SetActorEnableCollision(false);
  GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
  AttackDuration=0; AttackTarget.Reset();
  GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  DeathMeshLocation=GetMesh()->GetRelativeLocation(); DeathMeshRotation=GetMesh()->GetRelativeRotation();
  StartDeathAnimation();
  UE_LOG(LogTemp,Display,TEXT("SCPOV_FIREBAT_KILLED corpse_retained original_death=%d duration=%.2f"),bOriginalDeath,DeathDuration);
 }
 return Applied;
}

void ASCFirebat::DrawJet()
{
 TArray<FVector> V;
 TArray<int32> I;
 TArray<FColor> C;
 const float Time=GetWorld()->GetTimeSeconds();
 for(float Side:{-1.f,1.f})
 {
  const FVector Base(65,Side*43,8);
  const FVector Start=GetActorTransform().TransformPosition(Base);
  FHitResult Wall;
  float Limit=630;
  if(GetWorld()->LineTraceSingleByObjectType(Wall,Start,Start+GetActorForwardVector()*Limit,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,this))) Limit=Wall.Distance;
  // Each tapered ribbon has a bright spine and transparent edges.
  for(int n=0;n<40;n++)
  {
   const bool Smoke=n<5, Spark=n>=24;
   const float Phase=n*12.37f+Side*4;
   const float Age=FMath::Frac(Time*(Smoke?.85f:1.9f)+n*.618f);
   const float A=Phase+Time*(Smoke?.6f:2.f);
   const FVector Across(0,FMath::Cos(A),FMath::Sin(A));
   const float Length=Limit*(.72f+.24f*FMath::Sin(Phase+Time*6));
   const int Steps=Spark?1:20;
   for(int j=0;j<=Steps;j++)
   {
    float U=float(j)/Steps;
    float X=Spark?Age*(Limit-22)+U*22:Smoke?Limit*(.45f+.45f*Age+.09f*U):U*Length;
    X=FMath::Clamp(X,0.f,Limit);
    const float T=X/630;
    const float Wave=Phase+Time*12-X*.039f;
    const float Spread=(Spark?145:90)*T;
    FVector Center=Base+FVector(X,Spread*FMath::Cos(Phase)+T*24*FMath::Sin(Wave),
      Spread*FMath::Sin(Phase)+T*31*FMath::Cos(Wave*.78f)+T*T*85);
    if(Smoke) Center.Z+=Age*95+U*80;
    const float W=Spark?1.6f:Smoke?48*FMath::Sin(PI*U):(.9f+.25f*FMath::Sin(Wave))*(6+32*FMath::Sin(PI*U))*(1-U*U);
    FColor Color=Smoke?FColor(4,3,3,32*FMath::Sin(PI*U)*(1-Age)):
      Spark?FColor(255,135,22,220*(1-Age)):FColor(255,110*(1-U)*(1-U)+8,12*(1-U),145*(1-U));
    for(int k=-1;k<=1;k++)
    {
     V.Add(Center+Across*(k*W));
     FColor Pixel=Color;
     if(k) Pixel.A=0;
     C.Add(Pixel);
    }
    if(j) for(int k=0;k<2;k++)
    {
     int B=V.Num()-6+k;
     I.Append({B,B+1,B+3,B+1,B+4,B+3});
    }
   }
  }
 }
 if(!Jet->GetNumSections()) Jet->CreateMeshSection(0,V,I,{},{},C,{},false);
 else Jet->UpdateMeshSection(0,V,{},{},C,{});
}
