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
 int32 GetUnitType() const { return UnitType; }
 float GetMaxHealth() const { return UnitType==2?500.f:UnitType==1?240.f:100.f; }
 const TCHAR* GetUnitLabel() const { return UnitType==2?TEXT("SIEGE TANK"):UnitType==1?TEXT("FIREBAT"):TEXT("MARINE"); }
 bool HasUnitSwitchWarning() const;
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
 int32 UnitType=0;
 int32 StoredAmmo[3]={30,100,1};
 int32 StoredReserve[3]={900,600,40};
 float UnitSwitchWarningUntil=0.f;
 float FlameTime=0.f;
 float HullTurnInput=0.f;
 float CannonKick=0.f;
 UPROPERTY() TObjectPtr<UStaticMeshComponent> TankHull;
 UPROPERTY() TObjectPtr<UStaticMeshComponent> TankTurret;
 UPROPERTY() TObjectPtr<class USceneComponent> FlameView;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> FlameJets;
 FVector TurretPivot;
 FVector TurretMuzzle;
 void InitializeUnits();
 void UpdateUnitVisibility();
 bool ChangeUnit(int32 Type);
 void SelectMarine() { ChangeUnit(0); }
 void SelectFirebat() { ChangeUnit(1); }
 void SelectTank() { ChangeUnit(2); }
 int32 GetMagazineSize() const { return UnitType==2?1:UnitType==1?100:30; }
 float GetReloadDuration() const { return UnitType==2?1.8f:UnitType==1?2.2f:1.65f; }
 float GetFireInterval() const { return UnitType==2?2.f:bStimActive?.08f:.12f; }
 void FireFlames(const FVector& Start,const FVector& Direction);
 void FireCannon(const FVector& Start,const FVector& Direction);
 void DrawPlayerFlames();
 void TickUnits(float Dt);
 void TickUnitChecks(float Dt);
 void TickUnitCapture(float Dt);
 int32 UnitCheckStage=0;
 float UnitCheckTime=0.f;
 FVector UnitCheckPosition;
 float UnitCheckYaw=0.f;
 TWeakObjectPtr<class ASCZergling> UnitCheckTarget;
 TWeakObjectPtr<class ASCZergling> UnitCheckGuardedTarget;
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
