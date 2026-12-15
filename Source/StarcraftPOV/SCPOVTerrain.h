#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SCPOVTerrain.generated.h"
class UProceduralMeshComponent;
UCLASS()
class STARCRAFTPOV_API ASCPOVTerrain : public AActor
{
 GENERATED_BODY()
public:
 ASCPOVTerrain();
 static float HeightAt(float X,float Y);
protected:
 virtual void BeginPlay() override;
private:
 UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Terrain;
 void BuildTerrain();
};
