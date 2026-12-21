#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SCFirebat.generated.h"
class UStaticMeshComponent;
class UAnimSequence;
class ASCZergling;
UCLASS()
class STARCRAFTPOV_API ASCFirebat : public ACharacter
{
 GENERATED_BODY()
public:
 ASCFirebat();
 virtual void Tick(float DeltaSeconds) override;
 virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer) override;
 float GetMaxHealth() const { return Rifle?125.f:240.f; }
 float GetHealth() const { return Health; }
 bool IsDying() const { return Health<=0.f; }
 FName GetAnimationState() const { return AnimationState; }
 UAnimSequence* GetCurrentAnimation() const { return CurrentAnimation.Get(); }
 int32 GetAttackEventCount() const { return AttackEventCount; }
protected:
 bool Rifle=false;
 virtual void BeginPlay() override;
private:
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Armor;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Jet;
 UPROPERTY() TObjectPtr<UAnimSequence> Walk;
 FVector Home;
 int Waypoint=0;
 float PatrolTime=0;
 void DrawJet();
 UPROPERTY() TObjectPtr<UAnimSequence> StandAnimation;
 UPROPERTY() TObjectPtr<UAnimSequence> AttackAnimation;
 FName AnimationState=NAME_None;
 UPROPERTY() TObjectPtr<UAnimSequence> CurrentAnimation;
 UPROPERTY() TObjectPtr<UAnimSequence> FidgetAnimation;
 UPROPERTY() TObjectPtr<UAnimSequence> DeathAnimation;
 UPROPERTY() TArray<TObjectPtr<UAnimSequence>> AttackVariants;
 TWeakObjectPtr<ASCZergling> AttackTarget;
 int32 AttackVariantIndex=0;
 int32 AttackEventCount=0;
 int32 BurstShot=0;
 float AttackElapsed=0.f;
 float AttackDuration=0.f;
 float PatrolPause=1.f;
 UPROPERTY() TObjectPtr<UAnimSequence> VictoryAnimation;
 bool bVictoryPlayed=false;
 float VictoryRemaining=0.f;
 float IdleTime=0.f;
 float FidgetRemaining=0.f;
 float DeathPoseTime=0.f;
 float DeathDuration=1.f;
 bool bOriginalDeath=false;
 float Health = 240.f;
 float PulseCooldown = 0.f;
 float FlameTime = 0.f;

 float DeathTime=0.f;
 FVector DeathMeshLocation;
 FRotator DeathMeshRotation;
 void SetFlamesVisible(bool bVisible);
 void FireCone();
 void PlayVisual(FName State,UAnimSequence* Clip,bool bLoop,float Duration=0.f);
 void UpdateLocomotion(float DeltaSeconds);
 void BeginAttack(ASCZergling* Target);
 void TickAttack(float DeltaSeconds);
 void StartDeathAnimation();
};

UCLASS()
class STARCRAFTPOV_API ASCRifleAlly : public ASCFirebat
{
 GENERATED_BODY()
public:
 ASCRifleAlly() { Rifle=true; }
};
