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
 float GetMaxHealth() const { return Rifle?125.f:240.f; }
 float GetHealth() const { return Health; }
protected:
 bool Rifle=false;
 virtual void BeginPlay() override;
private:
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Armor;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Jet;
 UPROPERTY() TObjectPtr<UAnimationAsset> Walk;
 FVector Home;
 int Waypoint=0;
 float PatrolTime=0;
 void DrawJet();
 UPROPERTY() TObjectPtr<UAnimationAsset> StandAnimation;
 UPROPERTY() TObjectPtr<UAnimationAsset> AttackAnimation;
 int32 AnimationState = -1;
 float Health = 240.f;
 float PulseCooldown = 0.f;
 float FlameTime = 0.f;

 float DeathTime=0.f;
 FVector DeathMeshLocation;
 FRotator DeathMeshRotation;
 void SetFlamesVisible(bool bVisible);
 void FireCone();
 void SetCombatAnimation(bool bAttacking);
};

UCLASS()
class STARCRAFTPOV_API ASCRifleAlly : public ASCFirebat
{
 GENERATED_BODY()
public:
 ASCRifleAlly() { Rifle=true; }
};
