#include "SCMarine.h"
#include "SCCombatFX.h"
#include "GameFramework/Controller.h"
#include "SCPOVGameMode.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "DrawDebugHelpers.h"

ASCMarine::ASCMarine()
{
 PrimaryActorTick.bCanEverTick = true;
 GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
 GetCharacterMovement()->MaxWalkSpeed = 420.f;
 GetCharacterMovement()->JumpZVelocity = 440.f;
 GetCharacterMovement()->AirControl = .3f;
 Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
 Camera->SetupAttachment(GetCapsuleComponent());
 Camera->SetRelativeLocation(FVector(0, 0, 64));
 Camera->bUsePawnControlRotation = true;
 Camera->SetFieldOfView(95.f);
 Gun = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PrototypeRifle"));
 Gun->SetupAttachment(Camera);
 Gun->SetRelativeLocation(FVector(49, 20, -21));
 Gun->SetRelativeScale3D(FVector(.50f, .13f, .15f));
 Gun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Gun->CastShadow = false;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if (Cube.Succeeded()) Gun->SetStaticMesh(Cube.Object);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 // Centimetre-sized camera geometry: broad receiver and armored hands stay below/right of the reticle.
 auto Part = [this](const TCHAR* Name, UStaticMesh* Mesh, FVector Position, FVector Scale, FRotator Rotation)
 {
  UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
  Piece->SetupAttachment(Camera);
  Piece->SetStaticMesh(Mesh);
  Piece->SetRelativeLocation(Position);
  Piece->SetRelativeScale3D(Scale);
  Piece->SetRelativeRotation(Rotation);
  Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Piece->CastShadow = false;
 };
 Part(TEXT("RifleBarrel"), Cylinder.Object, FVector(80, 20, -19), FVector(.052f, .052f, .30f), FRotator(90, 0, 0));
 Part(TEXT("RifleMuzzleBrake"), Cylinder.Object, FVector(94, 20, -19), FVector(.085f, .085f, .07f), FRotator(90, 0, 0));
 Part(TEXT("RifleFrontShroud"), Cube.Object, FVector(69, 20, -21), FVector(.22f, .11f, .12f), FRotator::ZeroRotator);
 Part(TEXT("RifleStock"), Cube.Object, FVector(17, 21, -22), FVector(.22f, .10f, .12f), FRotator::ZeroRotator);
 Part(TEXT("RifleMagazine"), Cube.Object, FVector(45, 20, -34), FVector(.12f, .095f, .20f), FRotator(-12, 0, 0));
 Part(TEXT("RifleGrip"), Cube.Object, FVector(29, 20, -31), FVector(.08f, .075f, .16f), FRotator(-20, 0, 0));
 Part(TEXT("RifleCarryRail"), Cube.Object, FVector(49, 20, -9), FVector(.29f, .055f, .035f), FRotator::ZeroRotator);
 Part(TEXT("RifleRearSightPost"), Cube.Object, FVector(36, 20, -12), FVector(.035f, .055f, .07f), FRotator::ZeroRotator);
 Part(TEXT("RifleFrontSightPost"), Cube.Object, FVector(62, 20, -12), FVector(.035f, .055f, .07f), FRotator::ZeroRotator);
 Part(TEXT("RifleSightDot"), Cube.Object, FVector(62, 20, -6.5f), FVector(.018f, .025f, .018f), FRotator::ZeroRotator);
 Part(TEXT("RifleSidePlate"), Cube.Object, FVector(50, 27, -21), FVector(.25f, .015f, .08f), FRotator::ZeroRotator);
 Part(TEXT("GloveRight"), Cube.Object, FVector(28, 22, -33), FVector(.14f, .13f, .12f), FRotator(-12, 0, 0));
 Part(TEXT("ArmorRightForearm"), Cube.Object, FVector(10, 28, -40), FVector(.30f, .15f, .14f), FRotator(18, -18, 0));
 Part(TEXT("ArmorRightCuff"), Cube.Object, FVector(23, 24, -35), FVector(.08f, .17f, .15f), FRotator(18, -18, 0));
 Part(TEXT("AccentRightStripe"), Cube.Object, FVector(12, 28, -32), FVector(.11f, .15f, .018f), FRotator(18, -18, 0));
 Part(TEXT("GloveLeft"), Cube.Object, FVector(58, 14, -29), FVector(.15f, .13f, .12f), FRotator(0, 12, 0));
 Part(TEXT("ArmorLeftForearm"), Cube.Object, FVector(39, 6, -36), FVector(.32f, .14f, .13f), FRotator(20, 22, 0));
 Part(TEXT("ArmorLeftCuff"), Cube.Object, FVector(52, 11, -31), FVector(.08f, .16f, .15f), FRotator(20, 22, 0));
 Part(TEXT("AccentLeftStripe"), Cube.Object, FVector(42, 7, -29), FVector(.09f, .14f, .018f), FRotator(20, 22, 0));
}
void ASCMarine::BeginPlay()
{
 Super::BeginPlay();
 TArray<UStaticMeshComponent*> Pieces;
 GetComponents<UStaticMeshComponent>(Pieces);
 UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Prototype.M_Prototype"), nullptr, LOAD_NoWarn | LOAD_Quiet);
 for (UStaticMeshComponent* Piece : Pieces)
 {
  if (Base) Piece->SetMaterial(0, Base);
  FLinearColor Tint(.045f, .065f, .08f);
  const FString Name = Piece->GetName();
  if (Name.StartsWith(TEXT("Armor"))) Tint = FLinearColor(.035f, .14f, .28f);
  else if (Name.StartsWith(TEXT("Accent"))) Tint = FLinearColor(.42f, .045f, .025f);
  else if (Name.StartsWith(TEXT("Glove"))) Tint = FLinearColor(.018f, .022f, .026f);
  else if (Name == TEXT("RifleSightDot")) Tint = FLinearColor(.13f, .75f, .23f);
  if (UMaterialInstanceDynamic* Material = Piece->CreateDynamicMaterialInstance(0))
   Material->SetVectorParameterValue(TEXT("Tint"), Tint);
 }
 // Original rifle is a verified disconnected Marine mesh component; keep armored hands as fallback.
 if (UStaticMesh* OriginalRifle = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/SC2/MarineRifle/MarineRifle.MarineRifle"), nullptr, LOAD_NoWarn | LOAD_Quiet))
 {
  Gun->SetStaticMesh(OriginalRifle);
  Gun->SetMaterial(0, nullptr); // Use the imported mesh's Marine UV material, not the prototype MID.
  Gun->SetRelativeLocation(FVector(49, 20, -25));
  Gun->SetRelativeScale3D(FVector::OneVector);
  Gun->SetRelativeRotation(FRotator::ZeroRotator);
  for (UStaticMeshComponent* Piece : Pieces)
   if (Piece != Gun && Piece->GetName().StartsWith(TEXT("Rifle"))) Piece->SetVisibility(false);
  if (UStaticMesh* OriginalArms = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Imported/SC2/MarineArms/MarineArms.MarineArms"), nullptr, LOAD_NoWarn | LOAD_Quiet))
  {
   UStaticMeshComponent* Gauntlet = NewObject<UStaticMeshComponent>(this, TEXT("OriginalGauntlet"));
   AddInstanceComponent(Gauntlet);
   Gauntlet->SetupAttachment(Gun);
   Gauntlet->SetStaticMesh(OriginalArms);
   Gauntlet->SetRelativeTransform(FTransform::Identity);
   Gauntlet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Gauntlet->CastShadow = false;
   Gauntlet->RegisterComponent();
   for (UStaticMeshComponent* Piece : Pieces)
   {
    const FString Name = Piece->GetName();
    if (Name.StartsWith(TEXT("Armor")) || Name.StartsWith(TEXT("Glove")) || Name.StartsWith(TEXT("Accent"))) Piece->SetVisibility(false);
   }
  }
 }
 GunRest=Gun->GetRelativeLocation();
 CameraRest=Camera->GetRelativeLocation();
}
void ASCMarine::Tick(float Dt)
{
 Super::Tick(Dt);
 Recoil=FMath::FInterpTo(Recoil,0.f,Dt,13.f);
 const bool Falling=GetCharacterMovement()->IsFalling();
 if(bViewWasFalling && !Falling && !bDead) LandingViewTime=.32f;
 bViewWasFalling=Falling;
 StimViewTime=FMath::Max(0.f,StimViewTime-Dt);
 HitViewTime=FMath::Max(0.f,HitViewTime-Dt);
 LandingViewTime=FMath::Max(0.f,LandingViewTime-Dt);
 const float Speed=GetVelocity().Size2D();
 ViewPhase+=Dt*(bSprinting?12.f:8.f);
 FVector Offset=FVector::ZeroVector;
 FRotator Rotation=FRotator::ZeroRotator;
 ViewAnimationState=TEXT("Idle");
 if(Speed>10.f && !Falling)
 {
  const float Weight=FMath::Clamp(Speed/420.f,0.f,1.f);
  Offset=FVector(0,FMath::Sin(ViewPhase)*.7f,FMath::Cos(ViewPhase*2.f)*.45f)*Weight;
  ViewAnimationState=TEXT("Walk");
 }
 if(bSprinting && Speed>10.f) { Offset+=FVector(-4,3,-8); Rotation+=FRotator(-15,8,7); ViewAnimationState=TEXT("Sprint"); }
 if(Falling) { Offset.Z-=2.f; Rotation.Pitch-=4.f; ViewAnimationState=TEXT("Jump"); }
 if(LandingViewTime>0) { const float Pulse=FMath::Sin((1.f-LandingViewTime/.32f)*PI); Offset.Z-=Pulse*4.f; Rotation.Pitch-=Pulse*5.f; ViewAnimationState=TEXT("Land"); }
 if(StimViewTime>0) { const float Pulse=FMath::Sin((1.f-StimViewTime/.65f)*PI); Offset+=FVector(-5,-4,-4)*Pulse; Rotation+=FRotator(-8,-12,-12)*Pulse; ViewAnimationState=TEXT("Stim"); }
 if(bReloading)
 {
  ReloadViewTime+=Dt;
  const float Progress=FMath::Clamp(ReloadViewTime/1.65f,0.f,1.f);
  const float Pose=FMath::Sin(Progress*PI);
  Offset+=FVector(-7,-5,-9)*Pose;
  Rotation+=FRotator(-25,-14,-32)*Pose;
  ViewAnimationState=TEXT("Reload");
 }
 if(HitViewTime>0) { const float Pulse=HitViewTime/.25f; Offset.X-=3.f*Pulse; Rotation.Roll+=6.f*Pulse; ViewAnimationState=TEXT("Hit"); }
 if(bDead)
 {
  DeathViewTime+=Dt;
  const float Fall=FMath::Clamp(DeathViewTime/1.1f,0.f,1.f);
  Offset=FVector(-10,6,-25)*Fall; Rotation=FRotator(-55,15,25)*Fall;
  Camera->SetRelativeLocation(CameraRest+FVector(0,0,-58.f)*Fall);
  Camera->bUsePawnControlRotation=false;
  Camera->SetRelativeRotation(DeathCameraStart+FRotator(-12.f*Fall,0,32.f*Fall));
  ViewAnimationState=TEXT("Death");
 }
 ViewOffset=FMath::VInterpTo(ViewOffset,Offset,Dt,12.f);
 ViewRotation=FMath::RInterpTo(ViewRotation,Rotation,Dt,12.f);
 Gun->SetRelativeLocation(GunRest+ViewOffset+FVector(-Recoil*3.f,0,Recoil*.5f));
 Gun->SetRelativeRotation(ViewRotation+FRotator(Recoil*2.f,0,0));
}
bool ASCMarine::CanAct() const
{
 const ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode());
 return !bDead && Mode && Mode->IsRoundActive();
}
void ASCMarine::SetupPlayerInputComponent(UInputComponent* Input)
{
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("MoveForward", this, &ASCMarine::Forward);
 Input->BindAxis("MoveRight", this, &ASCMarine::Right);
 Input->BindAxis("Turn", this, &ASCMarine::Turn);
 Input->BindAxis("LookUp", this, &ASCMarine::Look);
 Input->BindAction("Jump", IE_Pressed, this, &ASCMarine::StartJump);
 Input->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
 Input->BindAction("Sprint", IE_Pressed, this, &ASCMarine::StartSprint);
 Input->BindAction("Sprint", IE_Released, this, &ASCMarine::StopSprint);
 Input->BindAction("Fire", IE_Pressed, this, &ASCMarine::StartFire);
 Input->BindAction("Fire", IE_Released, this, &ASCMarine::StopFire);
 Input->BindAction("Reload", IE_Pressed, this, &ASCMarine::Reload);
 Input->BindAction("Stim", IE_Pressed, this, &ASCMarine::ActivateStim);
}
void ASCMarine::Forward(float Value) { if (CanAct()) AddMovementInput(GetActorForwardVector(), Value); }
void ASCMarine::Right(float Value) { if (CanAct()) AddMovementInput(GetActorRightVector(), Value); }
void ASCMarine::Turn(float Value) { if (!bDead) AddControllerYawInput(Value); }
void ASCMarine::Look(float Value) { if (!bDead) AddControllerPitchInput(Value); }
void ASCMarine::StartJump() { if (CanAct()) Jump(); }
void ASCMarine::StartSprint() { if (CanAct()) { bSprinting = true; UpdateMovementSpeed(); } }
void ASCMarine::StopSprint() { bSprinting = false; UpdateMovementSpeed(); }
void ASCMarine::UpdateMovementSpeed()
{
 GetCharacterMovement()->MaxWalkSpeed = (bSprinting ? 650.f : 420.f) * (bStimActive ? 1.5f : 1.f);
}
float ASCMarine::GetStimTimeRemaining() const
{
 return !bDead && bStimActive && GetWorld() ? FMath::Max(0.f, float(StimEndsAt - GetWorld()->GetTimeSeconds())) : 0.f;
}
float ASCMarine::GetStimCooldownRemaining() const
{
 return !bDead && GetWorld() ? FMath::Max(0.f, float(StimReadyAt - GetWorld()->GetTimeSeconds())) : 0.f;
}
void ASCMarine::RefreshFireRate()
{
 if (GetWorldTimerManager().IsTimerActive(FireTimer))
  GetWorldTimerManager().SetTimer(FireTimer, this, &ASCMarine::Fire, bStimActive ? .08f : .12f, true);
}
void ASCMarine::ActivateStim()
{
 if (!CanAct() || bStimActive || Health <= 10.f || GetStimCooldownRemaining() > 0.f) return;
 Health -= 10.f;
 bStimActive = true;
 StimViewTime=.65f;
 ViewAnimationState=TEXT("Stim");
 StimEndsAt = GetWorld()->GetTimeSeconds() + 8.0;
 StimReadyAt = GetWorld()->GetTimeSeconds() + 12.0;
 UpdateMovementSpeed();
 RefreshFireRate();
 GetWorldTimerManager().SetTimer(StimTimer, this, &ASCMarine::FinishStim, 8.f, false);
}
void ASCMarine::FinishStim()
{
 bStimActive = false;
 StimEndsAt = 0.0;
 UpdateMovementSpeed();
 RefreshFireRate();
}
void ASCMarine::StartFire()
{
 if (!CanAct() || GetWorldTimerManager().IsTimerActive(FireTimer)) return;
 Fire();
 GetWorldTimerManager().SetTimer(FireTimer, this, &ASCMarine::Fire, bStimActive ? .08f : .12f, true);
}
void ASCMarine::StopFire() { GetWorldTimerManager().ClearTimer(FireTimer); }
void ASCMarine::Fire()
{
 if (!CanAct()) { StopFire(); return; }
 if (bReloading) return;
 if (Ammo <= 0) { Reload(); return; }
 --Ammo;
 Recoil=FMath::Min(Recoil+1.f,2.f);
 const FVector Start = Camera->GetComponentLocation();
 const FVector End = Start + Camera->GetForwardVector() * 12000.f;
 FHitResult Hit;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(MarineFire), true, this);
 const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
 const FVector Target = bHit ? Hit.ImpactPoint : End;
 DrawDebugLine(GetWorld(), Gun->GetComponentLocation() + Camera->GetForwardVector() * 30.f, Target, FColor(255, 195, 70), false, .055f, 0, 2.f);
 ASCCombatFX::Emit(GetWorld(),Gun->GetComponentLocation()+Camera->GetForwardVector()*45.f,Camera->GetForwardVector(),3);
 if(Controller) { FRotator R=Controller->GetControlRotation(); R.Pitch=FMath::ClampAngle(R.Pitch+.65f,-85.f,85.f); R.Yaw+=FMath::FRandRange(-.16f,.16f); Controller->SetControlRotation(R); }
 if (bHit)
 {
  DrawDebugPoint(GetWorld(), Target, 8.f, FColor::Orange, false, .15f);
  if (AActor* Victim = Hit.GetActor()) UGameplayStatics::ApplyPointDamage(Victim, 25.f, Camera->GetForwardVector(), Hit, GetController(), this, nullptr);
 }
}
void ASCMarine::Reload()
{
 if (!CanAct() || bReloading || Ammo >= 30 || ReserveAmmo <= 0) return;
 bReloading = true;
 ReloadViewTime=0.f;
 ViewAnimationState=TEXT("Reload");
 GetWorldTimerManager().SetTimer(ReloadTimer, this, &ASCMarine::FinishReload, 1.65f, false);
}
void ASCMarine::FinishReload()
{
 if (CanAct())
 {
  const int32 Count = FMath::Min(30 - Ammo, ReserveAmmo);
  Ammo += Count;
  ReserveAmmo -= Count;
 }
 bReloading = false;
}
float ASCMarine::TakeDamage(float Damage, FDamageEvent const& Event, AController* Instigator, AActor* Causer)
{
 if (!CanAct() || Damage <= 0.f) return 0.f;
 const float Applied = FMath::Min(Health, Damage);
 Health -= Applied;
 HitViewTime=.25f;
 ViewAnimationState=TEXT("Hit");
 if (Health <= 0.f)
 {
  DeathCameraStart=GetActorTransform().InverseTransformRotation(Camera->GetComponentQuat()).Rotator();
  bDead = true;
  ViewAnimationState=TEXT("Death");
  StopFire();
  GetWorldTimerManager().ClearTimer(StimTimer);
  bSprinting = false;
  StimReadyAt = 0.0;
  FinishStim();
  GetWorldTimerManager().ClearTimer(ReloadTimer);
  bReloading = false;
  GetCharacterMovement()->DisableMovement();
  if (ASCPOVGameMode* Mode = Cast<ASCPOVGameMode>(GetWorld()->GetAuthGameMode())) Mode->NotifyPlayerDied();
 }
 return Applied;
}
void ASCMarine::EndPlay(const EEndPlayReason::Type Reason)
{
 GetWorldTimerManager().ClearTimer(FireTimer);
 GetWorldTimerManager().ClearTimer(ReloadTimer);
 GetWorldTimerManager().ClearTimer(StimTimer);
 Super::EndPlay(Reason);
}
