#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SCCombatFX.generated.h"
UCLASS()
class STARCRAFTPOV_API ASCCombatFX : public AActor
{
 GENERATED_BODY()
public:
 ASCCombatFX();
 static void Emit(UWorld* World, const FVector& Position, const FVector& Direction, int32 Kind);
 virtual void Tick(float Dt) override;
private:
 UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Particles;
 struct FDrop { FVector Position, Velocity; float Size, Life; };
 TArray<FDrop> Drops;
 float Age=0;
 int32 Effect=0;
};
