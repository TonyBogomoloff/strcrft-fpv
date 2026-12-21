#include "SCZergling.h"
#include "SCCombatFX.h"
#include "Engine/DamageEvents.h"
#include "SCMarine.h"
#include "SCFirebat.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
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
 Species = FMath::Clamp(Value, 0, 2);
 Health = Species == 2 ? 600.f : Species == 1 ? 110.f : 75.f;
 GetCharacterMovement()->MaxWalkSpeed = Species == 2 ? 210.f : Species == 1 ? 220.f : 300.f;
 const float OldHalf = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 SetActorScale3D(Species == 2 ? FVector(2.8f) : Species == 1 ? FVector(1.05f,1.05f,1.9f) : FVector(1.f));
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
 const FString Unit=Species==2?TEXT("Ultralisk"):Species==1?TEXT("Hydralisk"):TEXT("Zergling");
 const FString Folder=TEXT("/Game/Imported/SC2/")+Unit+TEXT("/");
 USkeletalMesh* Original=LoadObject<USkeletalMesh>(nullptr,*(Folder+Unit+TEXT(".")+Unit));
 if(!Original) return;
 TArray<UStaticMeshComponent*> Parts; GetComponents<UStaticMeshComponent>(Parts);
 for(UStaticMeshComponent* Part:Parts) Part->SetVisibility(false);
 GetMesh()->SetSkeletalMesh(Original);
 GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 const float Height=Species==2?320.f:Species==1?175.f:85.f;
 const FBoxSphereBounds Bounds=Original->GetBounds();
 const float Scale=Height/FMath::Max(1.f,Bounds.BoxExtent.Z*2.f);
 const FVector ActorScale=GetActorScale3D();
 GetMesh()->SetRelativeScale3D(FVector(Scale/ActorScale.X,Scale/ActorScale.Y,Scale/ActorScale.Z));
 GetMesh()->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale/ActorScale.Z));
 GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
 WalkAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk.Walk")));
 AttackAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Attack.Attack")));
 StandAnimation=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Stand.Stand")));
 MeshRest=GetMesh()->GetRelativeLocation();
 MeshRotation=GetMesh()->GetRelativeRotation();
 CurrentVisualState=-1;
}
void ASCZergling::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 const ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 if(bDying)
 {
  DeathTime+=DeltaSeconds;
  const float T=FMath::SmoothStep(0.f,1.f,FMath::Clamp(DeathTime/.8f,0.f,1.f));
  GetMesh()->SetRelativeRotation(MeshRotation+FRotator(0,0,Species==1?82.f*T:58.f*T+9.f*FMath::Sin(PI*T)));
  GetMesh()->SetRelativeLocation(MeshRest+FVector(0,0,-(Species==1?12.f:6.f)*T+6.f*FMath::Sin(PI*T)));
  if(DeathTime>.85f) { GetMesh()->SetComponentTickEnabled(false); SetActorTickEnabled(false); }
  return;
 }
 HitReact=FMath::Max(0.f,HitReact-DeltaSeconds);
 GetMesh()->SetRelativeLocation(MeshRest+FVector(-8.f*FMath::Sin(HitReact/.18f*PI),0,0));
 if (!Mode || !Mode->IsRoundActive()) { GetCharacterMovement()->StopMovementImmediately(); return; }
 AActor* Target = UGameplayStatics::GetPlayerPawn(this,0);
 if(!Target) return;
 float Nearest = FVector::DistSquared2D(Target->GetActorLocation(),GetActorLocation());
 for(TActorIterator<ASCFirebat> It(GetWorld()); It; ++It)
 {
  if(It->GetHealth()<=0) continue;
  const float Dist = FVector::DistSquared2D(It->GetActorLocation(),GetActorLocation());
  if(Dist<Nearest) { Nearest=Dist; Target=*It; }
 }
 AttackVisualTime=FMath::Max(0.f,AttackVisualTime-DeltaSeconds);
 const int32 VisualState=AttackVisualTime>0?2:GetVelocity().Size2D()>15?1:0;
 if(VisualState!=CurrentVisualState)
 {
  UAnimSequence* Anim=VisualState==2?AttackAnimation.Get():VisualState==1?WalkAnimation.Get():StandAnimation.Get();
  if(Anim) GetMesh()->PlayAnimation(Anim,VisualState!=2);
  CurrentVisualState=VisualState;
 }
 AttackCooldown -= DeltaSeconds;
 LeapCooldown -= DeltaSeconds;
 FVector Delta = Target->GetActorLocation()-GetActorLocation();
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
 const float StopDistance = Species==1 && CanSee ? 850.f : Species==2 ? 195.f : 78.f;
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
 if(AttackWindup>0.f)
 {
  GetCharacterMovement()->StopMovementImmediately();
  ConsumeMovementInputVector();
  AttackWindup-=DeltaSeconds;
  if(AttackWindup<=0.f && AttackTarget.IsValid())
  {
   AActor* Victim=AttackTarget.Get();
   const FVector ToVictim=Victim->GetActorLocation()-GetActorLocation();
   FHitResult Contact;
   const bool Wall=GetWorld()->LineTraceSingleByChannel(Contact,GetActorLocation(),Victim->GetActorLocation(),ECC_Visibility,SightParams);
   if(!Wall || Contact.GetActor()==Victim)
   {
    if(Species==1)
    {
     const FVector Origin=GetActorLocation()+ToVictim.GetSafeNormal2D()*65.f+FVector(0,0,35.f);
     FActorSpawnParameters Params; Params.Owner=this;
     Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
     if(ASCSpine* Spine=GetWorld()->SpawnActor<ASCSpine>(ASCSpine::StaticClass(),Origin,ToVictim.Rotation(),Params))
      Spine->Velocity=(Victim->GetActorLocation()-Origin).GetSafeNormal()*1000.f;
     ASCCombatFX::Emit(GetWorld(),Origin,ToVictim,2);
    }
    else if(ToVictim.Size2D()<(Species==2?270.f:130.f) && FMath::Abs(ToVictim.Z)<200.f)
     UGameplayStatics::ApplyDamage(Victim,Species==2?30.f:9.f,GetController(),this,nullptr);
   }
   AttackTarget.Reset();
  }
 }
 else if(AttackCooldown<=0.f && CanSee && VerticalGap<240.f && Distance<(Species==1?1400.f:Species==2?260.f:115.f))
 {
  AttackTarget=Target;
  AttackWindup=Species==1?.3f:Species==2?.4f:.22f;
  AttackCooldown=Species==1?1.6f:Species==2?1.5f:.85f;
  AttackVisualTime=AttackAnimation?AttackAnimation->GetPlayLength():.65f;
  if(AttackAnimation) GetMesh()->PlayAnimation(AttackAnimation,false);
  CurrentVisualState=2;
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
   UGameplayStatics::ApplyDamage(Hit.GetActor(),12.f,nullptr,GetOwner(),nullptr);
  ASCCombatFX::Emit(GetWorld(),Hit.ImpactPoint,Hit.ImpactNormal,2);
  Destroy();
 }
 else SetActorLocation(End);
}
float ASCZergling::TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer)
{
 if (bDying || Damage <= 0.f) return 0.f;
 const float Applied = FMath::Min(Health, Damage);
 Health -= Applied;
 HitReact=.18f;
 FVector Point=GetActorLocation(), Normal=Causer?(Point-Causer->GetActorLocation()).GetSafeNormal():FVector::UpVector;
 if(Event.IsOfType(FPointDamageEvent::ClassID))
 { const auto& Hit=static_cast<const FPointDamageEvent&>(Event); Point=Hit.HitInfo.ImpactPoint; Normal=Hit.HitInfo.ImpactNormal; }
 ASCCombatFX::Emit(GetWorld(),Point,Normal,0);
 if (Health <= 0.f)
 {
  bDying = true;
  AttackTarget.Reset(); AttackWindup=0;
  GetCharacterMovement()->StopMovementImmediately();
  GetCharacterMovement()->DisableMovement();
  SetActorEnableCollision(false);
  GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  GetMesh()->bPauseAnims=true;
  // Settle airborne kills onto the world rather than leaving floating corpses.
  FHitResult Floor; FCollisionQueryParams Q(SCENE_QUERY_STAT(CorpseFloor),false,this);
  FCollisionObjectQueryParams O(ECC_WorldStatic);
  if(GetWorld()->LineTraceSingleByObjectType(Floor,GetActorLocation(),GetActorLocation()-FVector(0,0,3000),O,Q))
   SetActorLocation(Floor.ImpactPoint+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
  if (Instigator)
   if (ASCMarine* Marine = Cast<ASCMarine>(Instigator->GetPawn())) Marine->AddKill();
  if (ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode())) Mode->NotifyEnemyKilled();
  UE_LOG(LogTemp,Display,TEXT("SCPOV_CORPSE species=%d"),Species);
 }
 return Applied;
}
