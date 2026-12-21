#include "SCFirebat.h"
#include "SCCombatFX.h"
#include "SCPOVGameMode.h"
#include "SCZergling.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"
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
 GetCapsuleComponent()->InitCapsuleSize(48.f,96.f);
 GetCharacterMovement()->MaxWalkSpeed=0.f;
 bUseControllerRotationYaw=false;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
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
 for(int32 Side=0;Side<2;++Side)
 {
  UStaticMeshComponent* Flame=CreateDefaultSubobject<UStaticMeshComponent>(Side==0?TEXT("LeftFlame"):TEXT("RightFlame"));
  Flame->SetupAttachment(GetRootComponent());
  Flame->SetStaticMesh(Cone.Object);
  Flame->SetRelativeLocation(FVector(350,Side==0?-45:45,8));
  Flame->SetRelativeRotation(FRotator(90,0,0));
  Flame->SetRelativeScale3D(FVector(3.2f,3.2f,5.8f));
  Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Flame->SetCastShadow(false);
  Flame->SetVisibility(false);
  Flames.Add(Flame);
 }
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
  UMaterialInstanceDynamic* Fire=UMaterialInstanceDynamic::Create(Material,this);
  Fire->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1.f,.24f,.015f));
  Fire->SetScalarParameterValue(TEXT("Glow"),6.f);
  for(UStaticMeshComponent* Flame:Flames) if(Flame) Flame->SetMaterial(0,Fire);
 }
 if(USkeletalMesh* Original=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Imported/SC2/Firebat/Firebat.Firebat")))
 {
  const FBoxSphereBounds Bounds=Original->GetBounds();
  const float Scale=190.f/FMath::Max(1.f,2.f*Bounds.BoxExtent.Z);
  GetMesh()->SetSkeletalMesh(Original);
  GetMesh()->SetRelativeScale3D(FVector(Scale));
  GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
  GetMesh()->SetRelativeLocation(FVector(-Bounds.Origin.X*Scale,-Bounds.Origin.Y*Scale,-96.f-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
  GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  GetMesh()->SetVisibility(true);
  StandAnimation=LoadObject<UAnimationAsset>(nullptr,TEXT("/Game/Imported/SC2/Firebat/Stand.Stand"));
  AttackAnimation=LoadObject<UAnimationAsset>(nullptr,TEXT("/Game/Imported/SC2/Firebat/Attack.Attack"));
  for(UStaticMeshComponent* Piece:Armor) if(Piece) Piece->SetVisibility(false);
  SetCombatAnimation(false);
  UE_LOG(LogTemp,Display,TEXT("SCPOV_ASSET_FIREBAT_ORIGINAL scale=%.3f"),Scale);
 }
 UE_LOG(LogTemp,Display,TEXT("SCPOV_FIREBAT_READY"));
}
void ASCFirebat::SetCombatAnimation(bool bAttacking)
{
 const int32 Desired=bAttacking?1:0;
 if(AnimationState==Desired) return;
 AnimationState=Desired;
 UAnimationAsset* Animation=bAttacking && AttackAnimation ? AttackAnimation.Get() : StandAnimation.Get();
 if(Animation) GetMesh()->PlayAnimation(Animation,true);
}
void ASCFirebat::SetFlamesVisible(bool bVisible)
{
 for(UStaticMeshComponent* Flame:Flames) if(Flame) Flame->SetVisibility(false);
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
  float T=FMath::SmoothStep(0.f,1.f,FMath::Clamp(DeathTime/.9f,0.f,1.f));
  GetMesh()->SetRelativeRotation(DeathMeshRotation+FRotator(-85.f*T,0,0));
  GetMesh()->SetRelativeLocation(DeathMeshLocation+FVector(-25.f*T,0,-12.f*T));
  if(DeathTime>=1.f) { GetMesh()->SetComponentTickEnabled(false); SetActorTickEnabled(false); }
  return;
 }
 if(!GM || !GM->IsRoundActive()) { SetFlamesVisible(false); SetCombatAnimation(false); return; }
 PulseCooldown-=DeltaSeconds;
 FlameTime-=DeltaSeconds;
 if(FlameTime<=0) SetFlamesVisible(false);
 EmitCooldown-=DeltaSeconds;
 if(FlameTime>0 && EmitCooldown<=0)
 {
  for(float Side:{-1.f,1.f})
  {
   const FVector Origin=GetActorLocation()+GetActorForwardVector()*70.f+GetActorRightVector()*Side*45.f+FVector(0,0,8);
   FHitResult Wall; FCollisionQueryParams Q(SCENE_QUERY_STAT(FlameVisual),false,this);
   // Shorten the visible jet against nearby cover.
   FVector Direction=GetActorForwardVector();
   if(!GetWorld()->LineTraceSingleByChannel(Wall,Origin,Origin+Direction*120.f,ECC_Visibility,Q))
    ASCCombatFX::Emit(GetWorld(),Origin,Direction,1);
  }
  EmitCooldown=.065f;
 }
 ASCZergling* Nearest=nullptr;
 float BestDistance=FMath::Square(950.f);
 for(TActorIterator<ASCZergling> It(GetWorld());It;++It)
 {
  if(It->GetHealth()<=0.f) continue;
  const float Distance=FVector::DistSquared(GetActorLocation(),It->GetActorLocation());
  if(Distance<BestDistance) { BestDistance=Distance; Nearest=*It; }
 }
 if(!Nearest) { SetCombatAnimation(false); return; }
 SetCombatAnimation(BestDistance<=FMath::Square(700.f));
 FRotator Desired=(Nearest->GetActorLocation()-GetActorLocation()).Rotation();
 Desired.Pitch=0; Desired.Roll=0;
 SetActorRotation(FMath::RInterpTo(GetActorRotation(),Desired,DeltaSeconds,7.f));
 if(PulseCooldown<=0 && BestDistance<=FMath::Square(700.f)) { FireCone(); PulseCooldown=.25f; }
}
float ASCFirebat::TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer)
{
 ASCPOVGameMode* GM=Cast<ASCPOVGameMode>(UGameplayStatics::GetGameMode(this));
 if(Health<=0 || Damage<=0 || !GM || !GM->IsRoundActive() || !Causer || !Causer->IsA<ASCZergling>()) return 0;
 const float Applied=FMath::Min(Health,Damage);
 Health-=Applied;
 if(Health<=0)
 {
  SetFlamesVisible(false); FlameTime=0;
  SetActorEnableCollision(false);
  GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement();
  GetMesh()->bPauseAnims=true;
  DeathMeshLocation=GetMesh()->GetRelativeLocation(); DeathMeshRotation=GetMesh()->GetRelativeRotation();
  UE_LOG(LogTemp,Display,TEXT("SCPOV_FIREBAT_KILLED corpse_retained"));
 }
 return Applied;
}
