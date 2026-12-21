#include "SCCombatFX.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
ASCCombatFX::ASCCombatFX()
{
 PrimaryActorTick.bCanEverTick=true;
 Particles=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Particles"));
 SetRootComponent(Particles);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 Particles->SetStaticMesh(Sphere.Object);
 Particles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Particles->SetCastShadow(false);
}
void ASCCombatFX::Emit(UWorld* World,const FVector& Position,const FVector& Direction,int32 Kind)
{
 if(!World) return;
 ASCCombatFX* FX=World->SpawnActor<ASCCombatFX>(Position,FRotator::ZeroRotator);
 if(!FX) return;
 FX->Effect=Kind;
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,Kind==1?TEXT("/Game/Materials/M_CombatFlame.M_CombatFlame"):TEXT("/Game/Materials/M_Prototype.M_Prototype"));
 if(Base)
 {
  auto* M=UMaterialInstanceDynamic::Create(Base,FX);
  M->SetVectorParameterValue(TEXT("Tint"),Kind==1?FLinearColor(1,.24,.012):(Kind==2 || Kind==4 || Kind==6)?FLinearColor(.12,1,.008):(Kind==3 || Kind==5)?FLinearColor(1,.65,.1):FLinearColor(.22,.012,.09));
  M->SetScalarParameterValue(TEXT("Glow"),Kind==1?7.f:(Kind==2 || Kind==4 || Kind==6)?2.f:(Kind==3 || Kind==5)?8.f:0.f);
  FX->Particles->SetMaterial(0,M);
 }
 const int Count=Kind==6?40:Kind==5?30:Kind==4?3:Kind==1?12:Kind==3?5:14;
 for(int i=0;i<Count;++i)
 {
  FDrop D;
  D.Position=FVector::ZeroVector;
  D.Velocity=Direction.GetSafeNormal()*FMath::FRandRange(Kind==1?650.f:80.f,Kind==1?1050.f:230.f)+FMath::VRand()* (Kind==1?85.f:100.f);
  D.Size=Kind==1?FMath::FRandRange(10.f,23.f):Kind==3?3.f:FMath::FRandRange(1.3f,3.8f);
  D.Life=Kind==1?FMath::FRandRange(.4f,.62f):Kind==3?.07f:FMath::FRandRange(.25f,.65f);
  if(Kind==5 || Kind==6) { D.Velocity=FMath::VRand()*FMath::FRandRange(120.f,500.f)+Direction*150.f; D.Size=FMath::FRandRange(6.f,18.f); D.Life=FMath::FRandRange(.3f,.7f); }
  if(Kind==4) { D.Life=.18f; D.Velocity*=.08f; D.Size=FMath::FRandRange(2.f,5.f); }
  FX->Drops.Add(D);
  FX->Particles->AddInstance(FTransform(FQuat::Identity,D.Position,FVector(D.Size/50.f)));
 }
 FX->SetLifeSpan(.8f);
}
void ASCCombatFX::Tick(float Dt)
{
 Super::Tick(Dt); Age+=Dt;
 for(int i=0;i<Drops.Num();++i)
 {
  FDrop& D=Drops[i];
  D.Velocity.Z+=(Effect==1?190.f:-650.f)*Dt;
  if(Effect==1 && Age<D.Life)
  {
   FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(FlameCover),false,this);
   FCollisionObjectQueryParams O(ECC_WorldStatic);
   if(GetWorld()->LineTraceSingleByObjectType(Hit,GetActorLocation()+D.Position,GetActorLocation()+D.Position+D.Velocity*Dt,O,Q)) D.Life=0.001f;
  }
  D.Position+=D.Velocity*Dt;
  float T=FMath::Clamp(Age/D.Life,0.f,1.f);
  float Size=D.Size*(Effect==1?(1.f+T*2.7f):1.f)*FMath::Min(1.f,(1.f-T)*5.f);
  Particles->UpdateInstanceTransform(i,FTransform(FQuat::Identity,D.Position,FVector(Size/50.f)),false,i==Drops.Num()-1,true);
 }
}
