#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SCFirebat.generated.h"
class UStaticMeshComponent;
class UAnimationAsset;
UCLASS()
class STARCRAFTPOV_API ASCFirebat : public ACharacter
{
 GENERATED_BODY()
public:
 ASCFirebat();
 virtual void Tick(float DeltaSeconds) override;
 virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer) override;
 float GetHealth() const { return Health; }
protected:
 virtual void BeginPlay() override;
private:
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Armor;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flames;
 UPROPERTY() TObjectPtr<UAnimationAsset> StandAnimation;
 UPROPERTY() TObjectPtr<UAnimationAsset> AttackAnimation;
 int32 AnimationState = -1;
 float Health = 240.f;
 float PulseCooldown = 0.f;
 float FlameTime = 0.f;
 float EmitCooldown=0.f;
 float DeathTime=0.f;
 FVector DeathMeshLocation;
 FRotator DeathMeshRotation;
 void SetFlamesVisible(bool bVisible);
 void FireCone();
 void SetCombatAnimation(bool bAttacking);
};
