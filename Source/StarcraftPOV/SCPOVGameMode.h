#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SCPOVGameMode.generated.h"

UCLASS()
class STARCRAFTPOV_API ASCPOVGameMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 ASCPOVGameMode();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 bool IsRoundActive() const { return RoundState < 2; }
 void NotifyPlayerDied();
 void NotifyEnemyKilled();
 float GetTimeRemaining() const { return FMath::Max(0.f, RoundDuration - Elapsed); }
 int32 GetKills() const { return Kills; }
 int32 GetRoundState() const { return RoundState; }
 FVector GetExtractionLocation() const { return FVector(2200.f, 0.f, 120.f); }
private:
 void BuildOutpost();
 void SpawnWave();
 void TickSmokeChecks(float DeltaSeconds);
 void TickCaptureTour(float DeltaSeconds);
 bool bCaptureTour = false;
 float CaptureTourElapsed = 0.f;
 int32 CaptureTourStage = 0;
 bool bCaptureRequested = false;
 bool bCaptureTaken = false;
 bool bSmokeChecks = false;
 bool bSmokeFailed = false;
 bool bSmokePassed = false;
 bool bSmokeStarted = false;
 float SmokeElapsed = 0.f;
 double SmokeStimStartedAt = 0.0;
 int32 SmokeInputStage = 0;
 int32 SmokeInputAmmo = 0;
 float SmokeInputHealth = 0.f;
 double SmokeInputStartedAt = 0.0;
 FVector SmokeInputPosition = FVector::ZeroVector;
 TWeakObjectPtr<class ASCZergling> SmokeCorpse;
 AActor* AddBlock(const FVector& Position, const FVector& Scale, const FRotator& Rotation, bool bSphere = false, bool bCollision = true);
 float RoundDuration = 180.f;
 bool bNoEnemies = false;
 bool bAutoExtract = false;
 float Elapsed = 0.f;
 float NextWave = 3.f;
 float EndDelay = 0.f;
 int32 Kills = 0;
 int32 RoundState = 0;
 TArray<TWeakObjectPtr<AActor>> Ultralisks;
 UPROPERTY() TObjectPtr<AActor> Dropship;
};
