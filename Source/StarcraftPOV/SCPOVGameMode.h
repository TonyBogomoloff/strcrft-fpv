#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SCPOVGameMode.generated.h"

class ACharacter;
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
 void BuildOutpostDetails();
 void TickExpansion(float Dt);
 int32 ExpansionStage=0;
 float ExpansionTime=0.f,ExpansionTotal=0.f,ExpansionHealth=0.f;
 int32 ExpansionKills=0;
 TWeakObjectPtr<class ASCZergling> ExpansionEnemy;
 TWeakObjectPtr<class ASCFirebat> ExpansionCoveredAlly;
 TWeakObjectPtr<AActor> ExpansionCover;
 float ExpansionAllyHealth=0.f;
 float PlayDropshipAnimation(const TCHAR* Name,bool bLoop);
 void TickDropshipDeparture(float DeltaSeconds);
 void SpawnWave();
 void TickSmokeChecks(float DeltaSeconds);
 void TickAnimationChecks(float DeltaSeconds);
 bool bAnimationChecks=false;
 int32 AnimationCheckStage=0;
 float AnimationCheckElapsed=0.f;
 TArray<TWeakObjectPtr<class ASCZergling>> AnimationCheckZerg;
 TArray<TWeakObjectPtr<class ASCFirebat>> AnimationCheckAllies;
 TArray<TWeakObjectPtr<AActor>> AnimationCheckDummies;
 TSet<AActor*> ObservedAnimationAttacks;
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
 TArray<TWeakObjectPtr<ACharacter>> SmokeCorpses;
 double SmokeReloadStartedAt=0.0;
 bool bSmokeReloadSeen=false;
 bool bSmokeReloadDone=false;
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
 UPROPERTY() TObjectPtr<class USkeletalMeshComponent> DropshipVisual;
 int32 DropshipAnimationState=0;
 float DropshipAnimationTime=0.f;
 float DropshipTransitionDuration=0.f;
 uint8 DropshipAnimationMask=0;
};
