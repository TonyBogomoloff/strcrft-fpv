#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SCZergling.generated.h"
class UAnimSequence;
UCLASS()
class STARCRAFTPOV_API ASCZergling : public ACharacter
{
 GENERATED_BODY()
public:
 ASCZergling();
 virtual void Tick(float DeltaSeconds) override;
 virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer) override;
 void SetSpecies(int32 Value);
 int32 GetSpecies() const { return Species; }
 float GetMaxHealth() const { return Species==2?600.f:Species==1?110.f:75.f; }
 float GetHealth() const { return Health; }
 bool IsDying() const { return bDying; }
 FName GetAnimationState() const { return AnimationState; }
 UAnimSequence* GetCurrentAnimation() const { return CurrentAnimation.Get(); }
 int32 GetAttackEventCount() const { return AttackEventCount; }
protected:
 virtual void BeginPlay() override;
private:
 void PlayVisual(FName State, class UAnimSequence* Clip, bool bLoop, float Duration=0.f);
 void UpdateLocomotion(float DeltaSeconds);
 void StartDeathAnimation();
 void ApplyAppearance();
 void LoadOriginalModel();
 FVector LastPosition = FVector::ZeroVector;
 UPROPERTY() TObjectPtr<class UAnimSequence> WalkAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> AttackAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> StandAnimation;
 UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> AttackVariants;
 UPROPERTY() TObjectPtr<class UAnimSequence> FidgetAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> DeathAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> SpawnAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> CurrentAnimation;
 FName AnimationState=NAME_None;
 int32 AttackVariantIndex=0;
 int32 AttackEventCount=0;
 UPROPERTY() TObjectPtr<UAnimSequence> VictoryAnimation;
 bool bVictoryPlayed=false;
 float VictoryRemaining=0.f;
 float IdleTime=0.f;
 float FidgetRemaining=0.f;
 float SpawnRemaining=0.f;
 float DeathPoseTime=0.f;
 float DeathDuration=.85f;
 bool bOriginalDeath=false;
 FVector MeshRest;
 FRotator MeshRotation;
 float HitReact=0.f;
 float DeathTime=0.f;
 float AttackWindup=0.f;
 TWeakObjectPtr<AActor> AttackTarget;
 float AttackVisualTime = 0.f;
 float StuckTime = 0.f;
 float Health = 75.f;
 float AttackCooldown = 0.f;
 float LeapCooldown = 0.f;
 int32 Species = 0;
 bool bDying = false;
};
UCLASS()
class STARCRAFTPOV_API ASCSpine : public AActor
{
 GENERATED_BODY()
public:
 ASCSpine();
 virtual void Tick(float DeltaSeconds) override;
 FVector Velocity = FVector::ZeroVector;
private:
 float RemainingLife = 3.f;
 float TrailCooldown=0.f;
};
