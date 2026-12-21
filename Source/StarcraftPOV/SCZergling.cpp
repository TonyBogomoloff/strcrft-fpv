#include "SCZergling.h"
#include "SCCombatFX.h"
#include "Engine/DamageEvents.h"
#include "SCMarine.h"
#include "SCFirebat.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "DrawDebugHelpers.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SCPOVGameMode.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASCZergling::ASCZergling()
{
 PrimaryActorTick.bCanEverTick = true;
 GetCapsuleComponent()->InitCapsuleSize(40.f, 44.f);
 GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
 GetCharacterMovement()->MaxWalkSpeed = 300.f;
 GetCharacterMovement()->bRunPhysicsWithNoController = true;
 GetCharacterMovement()->bOrientRotationToMovement = true;
 GetCharacterMovement()->RotationRate = FRotator(0, 720, 0);
 GetCharacterMovement()->AirControl = .5f;
 GetCharacterMovement()->MaxStepHeight = 30.f;
 bUseControllerRotationYaw = false;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto Part = [this](const TCHAR* Name, UStaticMesh* Mesh, FVector Position, FVector Scale, FRotator Rotation)
 {
  UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
  Component->SetupAttachment(GetCapsuleComponent());
  Component->SetStaticMesh(Mesh);
  Component->SetRelativeLocation(Position);
  Component->SetRelativeScale3D(Scale);
  Component->SetRelativeRotation(Rotation);
  Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 };
 Part(TEXT("Carapace"), Sphere.Object, FVector(-8, 0, -6), FVector(.85f, .52f, .40f), FRotator::ZeroRotator);
 Part(TEXT("Head"), Sphere.Object, FVector(35, 0, -13), FVector(.4f, .36f, .28f), FRotator::ZeroRotator);
 Part(TEXT("LeftFang"), Cube.Object, FVector(54, -13, -19), FVector(.30f, .045f, .07f), FRotator(0, 24, 0));
 Part(TEXT("RightFang"), Cube.Object, FVector(54, 13, -19), FVector(.30f, .045f, .07f), FRotator(0, -24, 0));
 Part(TEXT("LeftFrontLeg"), Cube.Object, FVector(20, -32, -25), FVector(.10f, .48f, .09f), FRotator(0, -28, 35));
 Part(TEXT("RightFrontLeg"), Cube.Object, FVector(20, 32, -25), FVector(.10f, .48f, .09f), FRotator(0, 28, -35));
 Part(TEXT("LeftBackLeg"), Cube.Object, FVector(-28, -33, -25), FVector(.10f, .55f, .09f), FRotator(0, 30, 35));
 Part(TEXT("RightBackLeg"), Cube.Object, FVector(-28, 33, -25), FVector(.10f, .55f, .09f), FRotator(0, -30, -35));
 LeapCooldown = FMath::FRandRange(1.f, 3.f);
}
void ASCZergling::BeginPlay()
{
 Super::BeginPlay();
 LastPosition = GetActorLocation();
 ApplyAppearance();
 LoadOriginalModel();
}
void ASCZergling::SetSpecies(int32 Value)
{
 if(bDying) return;
 Species = FMath::Clamp(Value, 0, 4);
 Health = GetMaxHealth();
 GetCharacterMovement()->MaxWalkSpeed = Species==4?360.f:Species==3?190.f:Species == 2 ? 210.f : Species == 1 ? 220.f : 300.f;
 const float OldHalf = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 SetActorScale3D(Species==3?FVector(1.5f,1.5f,1.4f):Species == 2 ? FVector(2.8f) : Species == 1 ? FVector(1.05f,1.05f,1.9f) : FVector(1.f));
 const float Lift = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - OldHalf;
 if (Lift > 0) AddActorWorldOffset(FVector(0,0,Lift),false);
 ApplyAppearance();
 LoadOriginalModel();
}
void ASCZergling::ApplyAppearance()
{
 TArray<UStaticMeshComponent*> Parts;
 GetComponents<UStaticMeshComponent>(Parts);
 UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype"), nullptr, LOAD_NoWarn | LOAD_Quiet);
 for (UStaticMeshComponent* Part : Parts)
 {
  if(Base) Part->SetMaterial(0,Base);
  if (UMaterialInstanceDynamic* Material = Part->CreateDynamicMaterialInstance(0))
  {
   const bool bClaw = Part->GetName().Contains(TEXT("Fang")) || Part->GetName().Contains(TEXT("Leg"));
   const FLinearColor Body = Species==2 ? FLinearColor(.28f,.12f,.055f) : Species==1 ? FLinearColor(.12f,.27f,.08f) : FLinearColor(.26f,.055f,.31f);
   Material->SetVectorParameterValue(TEXT("Tint"), bClaw ? FLinearColor(.68f,.54f,.32f) : Body);
  }
 }
}
void ASCZergling::LoadOriginalModel()
{
 const FString Unit=Species==4?TEXT("Baneling"):Species==3?TEXT("Roach"):Species==2?TEXT("Ultralisk"):Species==1?TEXT("Hydralisk"):TEXT("Zergling");
 const FString Folder=TEXT("/Game/Imported/SC2/")+Unit+TEXT("/");
 USkeletalMesh* Original=LoadObject<USkeletalMesh>(nullptr,*(Folder+Unit+TEXT(".")+Unit));
 if(!Original) return;
 TArray<UStaticMeshComponent*> Parts; GetComponents<UStaticMeshComponent>(Parts);
 for(UStaticMeshComponent* Part:Parts) Part->SetVisibility(false);
 GetMesh()->SetSkeletalMesh(Original);
 GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 const float Height=GetVisualHeight();
 const FBoxSphereBounds Bounds=Original->GetBounds();
 const float Scale=Height/FMath::Max(1.f,Bounds.BoxExtent.Z*2.f);
 const FVector ActorScale=GetActorScale3D();
 GetMesh()->SetRelativeScale3D(FVector(Scale/ActorScale.X,Scale/ActorScale.Y,Scale/ActorScale.Z));
 GetMesh()->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale/ActorScale.Z));
 GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
 WalkAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk.Walk")));
 AttackAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Attack.Attack")),nullptr,LOAD_NoWarn|LOAD_Quiet);
 StandAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Stand.Stand")));
 auto Optional=[&](const TCHAR* Name) { return LoadObject<UAnimSequence>(nullptr,*(Folder+Name+TEXT(".")+Name),nullptr,LOAD_NoWarn|LOAD_Quiet); };
 AttackVariants.Reset();
 for(const TCHAR* Name:{TEXT("Attack"),TEXT("Attack01"),TEXT("Attack02")})
  if(UAnimSequence* Clip=Optional(Name)) AttackVariants.Add(Clip);
 FidgetAnimation=Optional(TEXT("Fidget"));
 VictoryAnimation=Optional(TEXT("StandVictory"));
 DeathAnimation=Optional(TEXT("Death"));
 SpawnAnimation=Optional(TEXT("Unburrow"));
 CurrentAnimation=nullptr; AnimationState=NAME_None;
 SpawnRemaining=SpawnAnimation?FMath::Clamp(SpawnAnimation->GetPlayLength(),.1f,1.5f):0.f;
 if(SpawnRemaining>0) PlayVisual(TEXT("Spawn"),SpawnAnimation,false,SpawnRemaining);
 MeshRest=GetMesh()->GetRelativeLocation();
 MeshRotation=GetMesh()->GetRelativeRotation();
}
void ASCZergling::PlayVisual(FName State,UAnimSequence* Clip,bool bLoop,float Duration)
{
 if(AnimationState==State && CurrentAnimation==Clip) return;
 AnimationState=State; CurrentAnimation=Clip;
 if(!Clip) return;
 GetMesh()->bPauseAnims=false;
 GetMesh()->SetComponentTickEnabled(true);
 GetMesh()->PlayAnimation(Clip,bLoop);
 if(UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance())
  Instance->SetPlayRate(Duration>0.f?Clip->GetPlayLength()/Duration:1.f);
}
void ASCZergling::UpdateLocomotion(float DeltaSeconds)
{
 if(AttackVisualTime>0.f || SpawnRemaining>0.f) return;
 if(GetVelocity().Size2D()>15.f)
 {
  IdleTime=0; FidgetRemaining=0;
  PlayVisual(TEXT("Walk"),WalkAnimation,true);
  return;
 }
 IdleTime+=DeltaSeconds;
 if(FidgetRemaining>0.f)
 {
  FidgetRemaining=FMath::Max(0.f,FidgetRemaining-DeltaSeconds);
  if(FidgetRemaining>0.f) return;
  IdleTime=0; PlayVisual(TEXT("Idle"),StandAnimation,true); return;
 }
 if(FidgetAnimation && IdleTime>=6.f)
 {
  IdleTime=0; FidgetRemaining=FMath::Clamp(FidgetAnimation->GetPlayLength(),.1f,4.f);
  PlayVisual(TEXT("Fidget"),FidgetAnimation,false,FidgetRemaining);
 }
 else PlayVisual(TEXT("Idle"),StandAnimation,true);
}
void ASCZergling::StartDeathAnimation()
{
 UAnimSequence* Clip=DeathAnimation;
 if(Species<=1)
 {
  const FString Unit=Species==1?TEXT("HydraliskDeath"):TEXT("ZerglingDeath");
  const FString Folder=TEXT("/Game/Imported/SC2/")+Unit+TEXT("/");
  USkeletalMesh* DeathMesh=LoadObject<USkeletalMesh>(nullptr,*(Folder+Unit+TEXT(".")+Unit),nullptr,LOAD_NoWarn|LOAD_Quiet);
  TArray<UAnimSequence*> CompatibleDeaths;
  if(DeathMesh) for(int32 Variant=0;Variant<=5;++Variant)
  {
   const FString Name=Variant==0?TEXT("Death"):FString::Printf(TEXT("Death%02d"),Variant);
   UAnimSequence* Candidate=LoadObject<UAnimSequence>(nullptr,*(Folder+Name+TEXT(".")+Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
   if(Candidate && Candidate->GetSkeleton()==DeathMesh->GetSkeleton()) CompatibleDeaths.Add(Candidate);
  }
  UAnimSequence* DeathClip=CompatibleDeaths.Num()?CompatibleDeaths[FMath::RandRange(0,CompatibleDeaths.Num()-1)]:nullptr;
  // Death models use their own skeleton; never play their sequence on the living mesh.
  if(DeathMesh && DeathClip && DeathClip->GetSkeleton()==DeathMesh->GetSkeleton())
  {
   GetMesh()->SetSkeletalMesh(DeathMesh);
   Clip=DeathClip;
  }
 }
 bOriginalDeath=Clip && GetMesh()->GetSkeletalMeshAsset() && Clip->GetSkeleton()==GetMesh()->GetSkeletalMeshAsset()->GetSkeleton();
 DeathPoseTime=bOriginalDeath?FMath::Min(Species==2?4.f:3.f,Clip->GetPlayLength()):0.f;
 DeathDuration=bOriginalDeath?FMath::Clamp(DeathPoseTime,.1f,6.f):.85f;
 PlayVisual(TEXT("Death"),bOriginalDeath?Clip:nullptr,false);
 if(bOriginalDeath) if(UAnimSingleNodeInstance* Instance=GetMesh()->GetSingleNodeInstance()) Instance->SetPlayRate(DeathPoseTime/DeathDuration);
 if(!bOriginalDeath) GetMesh()->bPauseAnims=true;
 SetLifeSpan(FMath::Max(30.f,DeathDuration+20.f));
}
void ASCZergling::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 const ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 if(bDying)
 {
  DeathTime+=DeltaSeconds;
  if(!bOriginalDeath)
  {
   const float T=FMath::SmoothStep(0.f,1.f,FMath::Clamp(DeathTime/.8f,0.f,1.f));
   GetMesh()->SetRelativeRotation(MeshRotation+FRotator(0,0,Species==1?82.f*T:58.f*T+9.f*FMath::Sin(PI*T)));
   GetMesh()->SetRelativeLocation(MeshRest+FVector(0,0,-(Species==1?12.f:6.f)*T+6.f*FMath::Sin(PI*T)));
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
 HitReact=FMath::Max(0.f,HitReact-DeltaSeconds);
 GetMesh()->SetRelativeLocation(MeshRest+FVector(-8.f*FMath::Sin(HitReact/.18f*PI),0,0));
 if (!Mode || !Mode->IsRoundActive())
 {
  GetCharacterMovement()->StopMovementImmediately(); ConsumeMovementInputVector();
  BanelingFuse=0; AttackVisualTime=0; AttackWindup=0; AttackTarget.Reset(); SpawnRemaining=0;
  if(Mode && Mode->GetRoundState()==3 && VictoryAnimation && !bVictoryPlayed)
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
 if(SpawnRemaining>0.f)
 {
  SpawnRemaining=FMath::Max(0.f,SpawnRemaining-DeltaSeconds);
  GetCharacterMovement()->StopMovementImmediately(); ConsumeMovementInputVector();
  if(SpawnRemaining<=0.f) PlayVisual(TEXT("Idle"),StandAnimation,true);
  return;
 }
 AActor* Target = UGameplayStatics::GetPlayerPawn(this,0);
 if(!Target) { UpdateLocomotion(DeltaSeconds); return; }
 float Nearest = FVector::DistSquared2D(Target->GetActorLocation(),GetActorLocation());
 for(TActorIterator<ASCFirebat> It(GetWorld()); It; ++It)
 {
  if(It->GetHealth()<=0) continue;
  const float Dist = FVector::DistSquared2D(It->GetActorLocation(),GetActorLocation());
  if(Dist<Nearest) { Nearest=Dist; Target=*It; }
 }
 AttackVisualTime=FMath::Max(0.f,AttackVisualTime-DeltaSeconds);
 UpdateLocomotion(DeltaSeconds);
 AttackCooldown -= DeltaSeconds;
 LeapCooldown -= DeltaSeconds;
 FVector Delta = Target->GetActorLocation()-GetActorLocation();
 const ACharacter* TargetCharacter=Cast<ACharacter>(Target);
 const float ExtraReach=TargetCharacter?FMath::Max(0.f,TargetCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius()-40.f):0.f;
 const float Distance = Delta.Size2D();
 const float VerticalGap = FMath::Abs(Delta.Z);
 Delta.Z=0;
 const FVector Direction=Delta.GetSafeNormal();
 FVector Steering=Direction;
 FCollisionQueryParams AvoidParams(SCENE_QUERY_STAT(ZergAvoid),false,this);
 FCollisionObjectQueryParams Objects;
 Objects.AddObjectTypesToQuery(ECC_WorldStatic);
 Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
 auto ClearDistance=[&](const FVector& Heading)
 {
  FHitResult Hit;
  const bool Blocked=GetWorld()->SweepSingleByObjectType(Hit,GetActorLocation(),GetActorLocation()+Heading*220.f,
   FQuat::Identity,Objects,FCollisionShape::MakeSphere(Species==2?80.f:27.f),AvoidParams);
  return Blocked?Hit.Distance:220.f;
 };
 FHitResult Sight;
 FCollisionQueryParams SightParams(SCENE_QUERY_STAT(ZergSight),false,this);
 const bool Blocked=GetWorld()->LineTraceSingleByChannel(Sight,GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,SightParams);
 const bool CanSee=!Blocked || Sight.GetActor()==Target;
 if(Species==4)
 {
  if(BanelingFuse<=0.f && CanSee && Distance<160.f+ExtraReach && VerticalGap<160.f+ExtraReach)
  { BanelingFuse=.7f; PlayVisual(TEXT("Armed"),StandAnimation,true); }
  if(BanelingFuse>0.f)
  {
   GetCharacterMovement()->StopMovementImmediately(); ConsumeMovementInputVector();
   BanelingFuse-=DeltaSeconds;
   GetMesh()->SetRelativeLocation(MeshRest+FVector(0,0,8.f*FMath::Abs(FMath::Sin(BanelingFuse*35.f))));
   if(BanelingFuse<=0.f) Detonate();
   return;
  }
 }
 const float StopDistance = (Species==3 && CanSee ? 600.f : Species==1 && CanSee ? 850.f : Species==2 ? 195.f : 78.f)+ExtraReach;
 if(Distance>StopDistance)
 {
  if(ClearDistance(Direction)<160.f)
  {
   FVector Left=Direction.RotateAngleAxis(-65.f,FVector::UpVector);
   FVector Right=Direction.RotateAngleAxis(65.f,FVector::UpVector);
   Steering=ClearDistance(Left)>ClearDistance(Right)?Left:Right;
  }
  AddMovementInput(Steering,1.f,true);
  StuckTime=FVector::DistSquared2D(GetActorLocation(),LastPosition)<FMath::Square(30.f*DeltaSeconds)?StuckTime+DeltaSeconds:0.f;
  if(Species==0 && StuckTime>.65f && LeapCooldown<=0 && GetCharacterMovement()->IsMovingOnGround())
  {
   LaunchCharacter(Steering*400.f+FVector(0,0,460.f),true,true); LeapCooldown=2.f; StuckTime=0;
  }
 }
 else
 {
  StuckTime=0;
  SetActorRotation(Direction.Rotation());
 }
 LastPosition=GetActorLocation();
 if(Species==0 && Distance<500 && Distance>150 && LeapCooldown<=0 && GetCharacterMovement()->IsMovingOnGround())
 {
  LaunchCharacter(Steering*650.f+FVector(0,0,330.f),true,true);
  LeapCooldown=FMath::FRandRange(2.6f,4.5f);
 }
 if(AttackVisualTime>0.f)
 {
  GetCharacterMovement()->StopMovementImmediately(); ConsumeMovementInputVector();
 }
 if(AttackWindup>0.f)
 {
  GetCharacterMovement()->StopMovementImmediately();
  ConsumeMovementInputVector();
  AttackWindup-=DeltaSeconds;
  if(AttackWindup<=0.f && AttackTarget.IsValid())
  {
   ++AttackEventCount;
   AActor* Victim=AttackTarget.Get();
   const ACharacter* VictimCharacter=Cast<ACharacter>(Victim);
   const float VictimReach=VictimCharacter?FMath::Max(0.f,VictimCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius()-40.f):0.f;
   const FVector ToVictim=Victim->GetActorLocation()-GetActorLocation();
   FHitResult Contact;
   const bool Wall=GetWorld()->LineTraceSingleByChannel(Contact,GetActorLocation(),Victim->GetActorLocation(),ECC_Visibility,SightParams);
   if(!Wall || Contact.GetActor()==Victim)
   {
    if(Species==1 || Species==3)
    {
     const FVector Origin=GetActorLocation()+ToVictim.GetSafeNormal2D()*65.f+FVector(0,0,35.f);
     FActorSpawnParameters Params; Params.Owner=this;
     Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
     if(ASCSpine* Spine=GetWorld()->SpawnActor<ASCSpine>(ASCSpine::StaticClass(),Origin,ToVictim.Rotation(),Params))
     {
      Spine->Velocity=(Victim->GetActorLocation()-Origin).GetSafeNormal()*(Species==3?750.f:1000.f);
      Spine->ImpactDamage=Species==3?20.f:12.f; Spine->bAcid=Species==3;
      if(Spine->bAcid) Spine->SetActorScale3D(FVector(1.7f));
     }
     ASCCombatFX::Emit(GetWorld(),Origin,ToVictim,2);
    }
    else if(ToVictim.Size2D()<(Species==2?270.f:130.f)+VictimReach && FMath::Abs(ToVictim.Z)<200.f+VictimReach)
     UGameplayStatics::ApplyDamage(Victim,Species==2?30.f:9.f,GetController(),this,nullptr);
   }
   AttackTarget.Reset();
  }
 }
 else if(Species!=4 && AttackVisualTime<=0.f && AttackCooldown<=0.f && CanSee && VerticalGap<240.f+ExtraReach && Distance<(Species==3?1000.f:Species==1?1400.f:Species==2?260.f:115.f)+ExtraReach)
 {
  AttackTarget=Target;
  UAnimSequence* Clip=AttackVariants.Num()?AttackVariants[AttackVariantIndex++%AttackVariants.Num()].Get():AttackAnimation.Get();
  AttackVisualTime=Clip?FMath::Clamp(Clip->GetPlayLength(),.35f,2.5f):.65f;
  // Source clips contain no gameplay notifies: contact occurs at 40% of the played clip.
  AttackWindup=AttackVisualTime*.4f;
  AttackCooldown=FMath::Max(AttackVisualTime,Species==3?2.f:Species==1?1.6f:Species==2?1.5f:.85f);
  IdleTime=0; FidgetRemaining=0;
  PlayVisual(TEXT("Attack"),Clip,false,AttackVisualTime);
  SetActorRotation(Direction.Rotation());
 }

}
ASCSpine::ASCSpine()
{
 PrimaryActorTick.bCanEverTick=true;
 UStaticMeshComponent* Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Spine"));
 SetRootComponent(Visual);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 Visual->SetStaticMesh(Cube.Object);
 Visual->SetRelativeScale3D(FVector(.30f,.14f,.14f));
 Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void ASCSpine::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 const ASCPOVGameMode* Mode=Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 if(!Mode || !Mode->IsRoundActive() || (RemainingLife-=DeltaSeconds)<=0) { Destroy(); return; }
 if(auto* Visual=Cast<UStaticMeshComponent>(GetRootComponent()))
 {
  if(!Visual->GetMaterial(0) || !Visual->GetMaterial(0)->IsA<UMaterialInstanceDynamic>())
   if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype")))
   { auto* M=UMaterialInstanceDynamic::Create(Base,this); M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.12,1,.008)); M->SetScalarParameterValue(TEXT("Glow"),3.f); Visual->SetMaterial(0,M); }
 }
 TrailCooldown-=DeltaSeconds;
 if(TrailCooldown<=0) { ASCCombatFX::Emit(GetWorld(),GetActorLocation(),-Velocity,4); TrailCooldown=.04f; }
 const FVector Start=GetActorLocation(), End=Start+Velocity*DeltaSeconds;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(SpineHit),false,this);
 Params.AddIgnoredActor(GetOwner());
 FHitResult Hit;
 if(GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(6.f),Params))
 {
  if(Cast<ASCMarine>(Hit.GetActor()) || Cast<ASCFirebat>(Hit.GetActor()))
   UGameplayStatics::ApplyDamage(Hit.GetActor(),ImpactDamage,nullptr,GetOwner(),nullptr);
  ASCCombatFX::Emit(GetWorld(),Hit.ImpactPoint,Hit.ImpactNormal,2);
  Destroy();
 }
 else SetActorLocation(End);
}
float ASCZergling::TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer)
{
 if (bDying || Damage <= 0.f) return 0.f;
 const float Applied = FMath::Min(Health, Damage*(Species==3?.7f:1.f));
 Health -= Applied;
 HitReact=.18f;
 FVector Point=GetActorLocation(), Normal=Causer?(Point-Causer->GetActorLocation()).GetSafeNormal():FVector::UpVector;
 if(Event.IsOfType(FPointDamageEvent::ClassID))
 { const auto& Hit=static_cast<const FPointDamageEvent&>(Event); Point=Hit.HitInfo.ImpactPoint; Normal=Hit.HitInfo.ImpactNormal; }
 ASCCombatFX::Emit(GetWorld(),Point,Normal,0);
 if (Health <= 0.f)
 {
  bDying = true; BanelingFuse=0.f;
  AttackTarget.Reset(); AttackWindup=0;
  GetCharacterMovement()->StopMovementImmediately();
  GetCharacterMovement()->DisableMovement();
  SetActorEnableCollision(false);
  GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  SpawnRemaining=0; AttackVisualTime=0;
  GetMesh()->SetRelativeLocation(MeshRest); GetMesh()->SetRelativeRotation(MeshRotation);
  // Settle airborne kills onto the world rather than leaving floating corpses.
  FHitResult Floor; FCollisionQueryParams Q(SCENE_QUERY_STAT(CorpseFloor),false,this);
  FCollisionObjectQueryParams O(ECC_WorldStatic);
  if(GetWorld()->LineTraceSingleByObjectType(Floor,GetActorLocation(),GetActorLocation()-FVector(0,0,3000),O,Q))
   SetActorLocation(Floor.ImpactPoint+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
  if (Instigator)
   if (ASCMarine* Marine = Cast<ASCMarine>(Instigator->GetPawn())) Marine->AddKill();
  if (ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode())) Mode->NotifyEnemyKilled();
  StartDeathAnimation();
  UE_LOG(LogTemp,Display,TEXT("SCPOV_CORPSE species=%d original_death=%d duration=%.2f"),Species,bOriginalDeath,DeathDuration);
 }
 return Applied;
}

void ASCZergling::Detonate()
{
 if(bDying) return;
 const ASCPOVGameMode* Mode=Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 if(!Mode || !Mode->IsRoundActive()) { BanelingFuse=0; return; }
 ++AttackEventCount;
 ASCCombatFX::Emit(GetWorld(),GetActorLocation(),FVector::UpVector,6);
 // Radius is measured from the victim's capsule surface so tanks can be hit too.
 for(TActorIterator<ACharacter> It(GetWorld());It;++It)
 {
  if(!Cast<ASCMarine>(*It) && !Cast<ASCFirebat>(*It)) continue;
  const FVector Delta=It->GetActorLocation()-GetActorLocation();
  const float Distance=FMath::Max(0.f,static_cast<float>(Delta.Size())-It->GetCapsuleComponent()->GetScaledCapsuleRadius());
  if(Distance>330.f) continue;
  FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(BanelingBlast),false,this);
  if(GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),It->GetActorLocation(),ECC_Visibility,Q) && Hit.GetActor()!=*It) continue;
  UGameplayStatics::ApplyDamage(*It,45.f*(1.f-Distance/500.f),GetController(),this,nullptr);
 }
 // Self-detonation is not a player kill and cannot leave a live attack or corpse collider.
 bDying=true; Health=0; BanelingFuse=0; AttackWindup=0; AttackTarget.Reset();
 GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false);
 SetActorHiddenInGame(true); SetActorTickEnabled(false); SetLifeSpan(.1f);
}
