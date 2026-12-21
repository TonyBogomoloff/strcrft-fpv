#include "SCTankShell.h"
#include "SCMarine.h"
#include "SCPOVGameMode.h"
#include "SCFirebat.h"
#include "SCZergling.h"
#include "SCCombatFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
ASCTankShell::ASCTankShell()
{
 PrimaryActorTick.bCanEverTick=true;
 Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell")); SetRootComponent(Visual);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 Visual->SetStaticMesh(Sphere.Object); Visual->SetRelativeScale3D(FVector(.22f,.055f,.055f));
 Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision); Visual->SetCastShadow(false);
}
void ASCTankShell::Launch(const FVector& Direction,AActor* Source)
{
 Shooter=Source;
 if(APawn* Pawn=Cast<APawn>(Source)) ShooterController=Pawn->GetController();
 Velocity=Direction.GetSafeNormal()*3200.f; SetActorRotation(Direction.Rotation());
 if(UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype")))
 {
  auto* M=UMaterialInstanceDynamic::Create(Base,this);
  M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1,.55,.08)); M->SetScalarParameterValue(TEXT("Glow"),8.f);
  Visual->SetMaterial(0,M);
 }
 SetLifeSpan(4.f);
}
void ASCTankShell::Tick(float Dt)
{
 Super::Tick(Dt);
 const auto* Mode=Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 if(!Mode || !Mode->IsRoundActive()) { Destroy(); return; }
 const FVector From=GetActorLocation(),To=From+Velocity*Dt;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(TankShell),false,this); Query.AddIgnoredActor(Shooter.Get());
 FHitResult Hit;
 if(GetWorld()->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(3.f),Query))
 {
  Impact(GetWorld(),Hit,Velocity.GetSafeNormal(),Shooter.Get(),ShooterController.Get()); Destroy(); return;
 }
 SetActorLocation(To);
}
void ASCTankShell::Impact(UWorld* World,const FHitResult& Hit,const FVector& Direction,AActor* Source,AController* Instigator)
{
 if(!World || !Source) return;
 const FVector Center=Hit.ImpactPoint+Hit.ImpactNormal*6.f;
 ASCCombatFX::Emit(World,Center,Hit.ImpactNormal,5);
 if(AActor* Direct=Hit.GetActor()) UGameplayStatics::ApplyPointDamage(Direct,110.f,Direction,Hit,Instigator,Source,nullptr);
 TArray<TWeakObjectPtr<AActor>> Victims;
 for(TActorIterator<ACharacter> It(World);It;++It)
 {
  AActor* Unit=*It;
  if(Unit==Source || Unit==Hit.GetActor() || (!Cast<ASCZergling>(Unit) && !Cast<ASCFirebat>(Unit))) continue;
  if(FVector::DistSquared(Center,Unit->GetActorLocation())>FMath::Square(260.f)) continue;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(TankBlast),false,Source); FHitResult Cover;
  if(!World->LineTraceSingleByChannel(Cover,Center,Unit->GetActorLocation(),ECC_Visibility,Query) || Cover.GetActor()==Unit) Victims.Add(Unit);
 }
 for(auto Victim:Victims) if(Victim.IsValid()) UGameplayStatics::ApplyDamage(Victim.Get(),35.f,Instigator,Source,nullptr);
}
