#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SCMarine.generated.h"
class UCameraComponent;
class UStaticMeshComponent;
UCLASS()
class STARCRAFTPOV_API ASCMarine : public ACharacter
{
 GENERATED_BODY()
public:
 ASCMarine();
 virtual void Tick(float DeltaSeconds) override;
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
 virtual float TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer) override;
 float GetHealth() const { return Health; }
 int32 GetAmmo() const { return Ammo; }
 int32 GetReserveAmmo() const { return ReserveAmmo; }
 bool IsReloading() const { return bReloading; }
 int32 GetKills() const { return Kills; }
 float GetStimTimeRemaining() const;
 float GetStimCooldownRemaining() const;
 void ActivateStim();
 FName GetViewAnimationState() const { return ViewAnimationState; }
 bool IsTopDown() const { return bTopDown; }
 FVector GetAimMarker() const;
 void ToggleCamera();
 void AddKill() { ++Kills; }
protected:
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
 UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Gun;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> TacticalCamera;
 UPROPERTY() TObjectPtr<class UAnimSequence> BodyIdle;
 UPROPERTY() TObjectPtr<class UAnimSequence> BodyWalk;
 UPROPERTY() TObjectPtr<class UAnimSequence> BodyAttack;
 UPROPERTY() TObjectPtr<class UAnimSequence> BodyDeath;
 UPROPERTY() TObjectPtr<class UAnimSequence> BodyCurrent;
 bool bTopDown=false;
 float CameraBlend=0.f;
 float CameraDistance=1900.f;
 float TargetCameraDistance=1900.f;
 void ZoomCamera(float Steps);
 void ZoomIn() { ZoomCamera(1.f); }
 void ZoomOut() { ZoomCamera(-1.f); }
 float SavedPitch=0.f;
 float AttackPoseTime=0.f;
 void GetShot(FVector& Start,FVector& Direction) const;
 void TickCameraChecks(float Dt);
 int32 CameraCheckStage=0;
 float CameraCheckTime=0.f;
 FVector CameraCheckPosition;
 FVector GunRest;
 FVector CameraRest;
 FVector ViewOffset=FVector::ZeroVector;
 FRotator ViewRotation=FRotator::ZeroRotator;
 FName ViewAnimationState=TEXT("Idle");
 float ViewPhase=0.f;
 float ReloadViewTime=0.f;
 float StimViewTime=0.f;
 float HitViewTime=0.f;
 float LandingViewTime=0.f;
 float DeathViewTime=0.f;
 FRotator DeathCameraStart=FRotator::ZeroRotator;
 bool bViewWasFalling=false;
 float Recoil=0.f;
 float Health = 100.f;
 int32 Ammo = 30;
 int32 ReserveAmmo = 900;
 int32 Kills = 0;
 bool bReloading = false;
 bool bDead = false;
 bool bSprinting = false;
 bool bStimActive = false;
 double StimEndsAt = 0.0;
 double StimReadyAt = 0.0;
 FTimerHandle StimTimer;
 FTimerHandle FireTimer;
 FTimerHandle ReloadTimer;
 bool CanAct() const;
 void Forward(float Value);
 void Right(float Value);
 void Turn(float Value);
 void Look(float Value);
 void StartJump();
 void UpdateMovementSpeed();
 void RefreshFireRate();
 void FinishStim();
 void StartSprint();
 void StopSprint();
 void StartFire();
 void StopFire();
 void Fire();
 void Reload();
 void FinishReload();
};
