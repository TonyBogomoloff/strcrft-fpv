#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SCTankShell.generated.h"
UCLASS()
class STARCRAFTPOV_API ASCTankShell : public AActor
{
 GENERATED_BODY()
public:
 ASCTankShell();
 virtual void Tick(float Dt) override;
 void Launch(const FVector& Direction,AActor* Source);
 static void Impact(UWorld* World,const FHitResult& Hit,const FVector& Direction,AActor* Source,AController* Instigator);
private:
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> Visual;
 TWeakObjectPtr<AActor> Shooter;
 TWeakObjectPtr<AController> ShooterController;
 FVector Velocity=FVector::ZeroVector;
};
