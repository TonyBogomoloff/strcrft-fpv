#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SCZergling.generated.h"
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
protected:
 virtual void BeginPlay() override;
private:
 void ApplyAppearance();
 void LoadOriginalModel();
 FVector LastPosition = FVector::ZeroVector;
 UPROPERTY() TObjectPtr<class UAnimSequence> WalkAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> AttackAnimation;
 UPROPERTY() TObjectPtr<class UAnimSequence> StandAnimation;
 FVector MeshRest;
 FRotator MeshRotation;
 float HitReact=0.f;
 float DeathTime=0.f;
 float AttackWindup=0.f;
 TWeakObjectPtr<AActor> AttackTarget;
 float AttackVisualTime = 0.f;
 int32 CurrentVisualState = -1;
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
