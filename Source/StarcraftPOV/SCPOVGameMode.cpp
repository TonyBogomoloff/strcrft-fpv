#include "SCPOVGameMode.h"
#include "SCPOVHUD.h"
#include "SCMarine.h"
#include "SCZergling.h"
#include "SCFirebat.h"
#include "SCPOVTerrain.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/DamageEvents.h"
#include "HAL/PlatformMisc.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/SkyAtmosphereComponent.h"

ASCPOVGameMode::ASCPOVGameMode()
{
 PrimaryActorTick.bCanEverTick = true;
 DefaultPawnClass = ASCMarine::StaticClass();
 HUDClass = ASCPOVHUD::StaticClass();
}
AActor* ASCPOVGameMode::AddBlock(const FVector& Position, const FVector& Scale, const FRotator& Rotation, bool bSphere, bool bCollision)
{
 AActor* Actor = GetWorld()->SpawnActor<AActor>(Position, Rotation);
 if (!Actor) return nullptr;
 UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Actor);
 Actor->SetRootComponent(Mesh);
 Mesh->SetMobility(EComponentMobility::Movable);
 Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bSphere ? TEXT("/Engine/BasicShapes/Sphere.Sphere") : TEXT("/Engine/BasicShapes/Cube.Cube")));
 if(UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype")))
 {
  UMaterialInstanceDynamic* Instance=UMaterialInstanceDynamic::Create(Material,Mesh);
  FLinearColor Tint = bSphere ? FLinearColor(.24f,.16f,.09f) : FLinearColor(.14f,.19f,.22f);
  if(Scale.X>100) Tint=FLinearColor(.14f,.10f,.065f);
  if(Position.X==2200 && Position.Z<50) Tint=FLinearColor(.06f,.3f,.4f);
  Instance->SetVectorParameterValue(TEXT("Tint"),Tint);
  Instance->SetScalarParameterValue(TEXT("Glow"),Position.X==2200 && Position.Z<50 ? .4f:0.f);
  Mesh->SetMaterial(0,Instance);
 }
 if(bSphere) if(UMaterialInterface* Rock=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Rock.M_Rock"))) Mesh->SetMaterial(0,Rock);
 Mesh->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
 Mesh->SetCollisionResponseToAllChannels(ECR_Block);
 Mesh->SetCastShadow(true);
 Mesh->RegisterComponent();
 Actor->SetActorLocationAndRotation(Position, Rotation);
 Actor->SetActorScale3D(Scale);
 return Actor;
}
void ASCPOVGameMode::BuildOutpost()
{
 GetWorld()->SpawnActor<ASCPOVTerrain>(FVector::ZeroVector,FRotator::ZeroRotator);
 auto AddOriginalStructure=[this](const TCHAR* Unit,const FVector& Position,float TargetLength,float TargetWidth=0.f)
 {
  const FString AssetPath=FString::Printf(TEXT("/Game/Imported/SC2/%s/%s.%s"),Unit,Unit,Unit);
  USkeletalMesh* Original=LoadObject<USkeletalMesh>(nullptr,*AssetPath);
  if(!Original) return false;
  AActor* Building=GetWorld()->SpawnActor<AActor>();
  if(!Building) return false;
  const FBoxSphereBounds Bounds=Original->GetBounds();
  const float Scale=TargetWidth>0.f
   ? FMath::Min(TargetLength/FMath::Max(1.f,2.f*Bounds.BoxExtent.X),TargetWidth/FMath::Max(1.f,2.f*Bounds.BoxExtent.Y))
   : TargetLength/FMath::Max(1.f,2.f*FMath::Max(Bounds.BoxExtent.X,Bounds.BoxExtent.Y));
  // Coarse body collision excludes roof antennas and keeps the central corridor open.
  const FVector CollisionHalf(FMath::Max(40.f,static_cast<float>(Bounds.BoxExtent.X)*Scale*.88f),FMath::Max(40.f,static_cast<float>(Bounds.BoxExtent.Y)*Scale*.88f),FMath::Max(60.f,static_cast<float>(Bounds.Origin.Z+Bounds.BoxExtent.Z)*Scale*.5f));
  UBoxComponent* Collision=NewObject<UBoxComponent>(Building);
  Building->SetRootComponent(Collision);
  Collision->SetMobility(EComponentMobility::Movable);
  Collision->SetBoxExtent(CollisionHalf);
  Collision->SetCollisionProfileName(TEXT("BlockAll"));
  Collision->SetCollisionObjectType(ECC_WorldStatic);
  Collision->RegisterComponent();
  const float GroundZ=ASCPOVTerrain::HeightAt(Position.X,Position.Y);
  Building->SetActorLocation(FVector(Position.X,Position.Y,GroundZ+CollisionHalf.Z));
  USkeletalMeshComponent* Visual=NewObject<USkeletalMeshComponent>(Building);
  Visual->SetupAttachment(Collision);
  Visual->SetSkeletalMesh(Original);
  Visual->SetRelativeScale3D(FVector(Scale));
  // SC2 building pivot Z=0 is the ground plane; negative vertices are buried foundations.
  Visual->SetRelativeLocation(FVector(-Bounds.Origin.X*Scale,-Bounds.Origin.Y*Scale,-CollisionHalf.Z));
  Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Visual->SetCastShadow(true);
  Visual->bCastDynamicShadow=true;
  Visual->RegisterComponent();
  const FString AnimationPath=FString::Printf(TEXT("/Game/Imported/SC2/%s/Stand.Stand"),Unit);
  if(UAnimationAsset* Idle=LoadObject<UAnimationAsset>(nullptr,*AnimationPath)) Visual->PlayAnimation(Idle,true);
  UE_LOG(LogTemp,Display,TEXT("SCPOV_ORIGINAL_BUILDING_READY %s scale=%.3f"),Unit,Scale);
  return true;
 };
 // Broken defensive perimeter: large gaps keep direct-chasing creatures navigable.
 for (int32 Side=-1; Side<=1; Side+=2)
 {
  for (int32 Row=-2; Row<=2; ++Row)
  {
   AddBlock(FVector(Row*850.f,Side*2100.f,80), FVector(5.5f,1.5f,1.6f), FRotator(0,Row*3.f,0));
   AddBlock(FVector(Side*3200.f,Row*900.f,90), FVector(1.7f,5.f,1.8f), FRotator::ZeroRotator);
  }
  if(!AddOriginalStructure(Side<0?TEXT("Barracks"):TEXT("SupplyDepot"),FVector(-1800,Side*1300.f,0),Side<0?900.f:700.f))
  {
   AddBlock(FVector(-1800,Side*1300.f,260), FVector(8,5,5.2f), FRotator::ZeroRotator);
   AddBlock(FVector(-1800,Side*1300.f,550), FVector(8.7f,5.7f,.6f), FRotator::ZeroRotator);
   AddBlock(FVector(-2400,Side*1300.f,720), FVector(.3f,.3f,9), FRotator::ZeroRotator);
  }
 }
 // The original bunker is solid cover; the walk-in blockout is only a missing-asset fallback.
 if(!AddOriginalStructure(TEXT("Bunker"),FVector(-900,0,0),1200.f,1100.f))
 {
  AddBlock(FVector(-900,0,8),FVector(11,10,.16f),FRotator::ZeroRotator);
  AddBlock(FVector(-1450,0,170),FVector(1,11,3.4f),FRotator::ZeroRotator);
  AddBlock(FVector(-900,-500,170),FVector(11,1,3.4f),FRotator::ZeroRotator);
  AddBlock(FVector(-900,500,170),FVector(11,1,3.4f),FRotator::ZeroRotator);
  AddBlock(FVector(-900,0,360),FVector(12,11,.6f),FRotator::ZeroRotator);
  for(int32 Side=-1;Side<=1;Side+=2)
  {
   AddBlock(FVector(-350,Side*335.f,65),FVector(1,4.3f,1.3f),FRotator::ZeroRotator);
   AddBlock(FVector(-350,Side*335.f,285),FVector(1,4.3f,1.1f),FRotator::ZeroRotator);
   AddBlock(FVector(-350,Side*520.f,180),FVector(1,.6f,1),FRotator::ZeroRotator);
   AddBlock(FVector(-350,Side*150.f,180),FVector(1,.6f,1),FRotator::ZeroRotator);
  }
  AddBlock(FVector(-350,0,300),FVector(1,2.4f,.8f),FRotator::ZeroRotator);
  AddBlock(FVector(-920,0,435),FVector(4,4,.9f),FRotator::ZeroRotator);
  APointLight* BunkerLamp=GetWorld()->SpawnActor<APointLight>(FVector(-900,0,290),FRotator::ZeroRotator);
  if(BunkerLamp) { BunkerLamp->GetLightComponent()->SetMobility(EComponentMobility::Movable); CastChecked<UPointLightComponent>(BunkerLamp->GetLightComponent())->SetIntensity(9000); CastChecked<UPointLightComponent>(BunkerLamp->GetLightComponent())->SetAttenuationRadius(1000); BunkerLamp->GetLightComponent()->SetLightColor(FLinearColor(.2f,.55f,1.f)); }
 }
 FActorSpawnParameters AllyParams;
 AllyParams.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
 GetWorld()->SpawnActor<ASCFirebat>(ASCFirebat::StaticClass(),FVector(-100,-620,100),FRotator(0,-25,0),AllyParams);
 GetWorld()->SpawnActor<ASCRifleAlly>(ASCRifleAlly::StaticClass(),FVector(150,310,140),FRotator::ZeroRotator,AllyParams);
 GetWorld()->SpawnActor<ASCFirebat>(ASCFirebat::StaticClass(),FVector(-100,620,100),FRotator(0,25,0),AllyParams);
 // Scattered perimeter rocks and a landing pad on the east side.
 FRandomStream Random(1701);
 for (int32 Index=0; Index<42; ++Index)
 {
  float Angle=Index*2.f*PI/42.f;
  float Radius=Random.FRandRange(4500,6200);
  AddBlock(FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,110), FVector(Random.FRandRange(3,8),Random.FRandRange(3,6),Random.FRandRange(2,5)), FRotator(0,Random.FRandRange(0,180),0),true);
 }
 AddBlock(FVector(2200,0,8),FVector(10,12,.16f),FRotator::ZeroRotator);
 for (int32 Side=-1;Side<=1;Side+=2)
 {
  AddBlock(FVector(2200,Side*550.f,28),FVector(9,.18f,.25f),FRotator::ZeroRotator);
  AddBlock(FVector(2200+Side*450.f,0,28),FVector(.18f,11,.25f),FRotator::ZeroRotator);
 }
 UMaterialInterface* OriginalSky=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_SC2Sky.M_SC2Sky"));
 // Low warm sunlight reveals silhouettes; restrained sky fill preserves ground shadows.
 ADirectionalLight* Sun=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,3000),FRotator::ZeroRotator);
 if(Sun)
 {
  // ADirectionalLight has a rotated root by default; set the final world rotation explicitly.
  UDirectionalLightComponent* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
  Light->SetMobility(EComponentMobility::Movable);
  Sun->SetActorRotation(FRotator(-32,-35,0));
  Light->SetIntensity(2.6f);
  Light->SetLightColor(FLinearColor(1.f,.88f,.72f));
  Light->SetAtmosphereSunLight(OriginalSky==nullptr);
  Light->SetLightSourceAngle(.75f);
  Light->SetCastShadows(true);
  Light->SetDynamicShadowDistanceMovableLight(14000.f);
  Light->SetDynamicShadowCascades(4);
  Light->SetCascadeDistributionExponent(2.5f);
  Light->ContactShadowLength=.08f;
  Light->SetShadowBias(.2f);
  Light->SetShadowSlopeBias(.3f);
 }
 for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
 {
  UE_LOG(LogTemp,Display,TEXT("SCPOV_LIGHT name=%s rotation=%s intensity=%.2f"),*It->GetName(),*It->GetActorRotation().ToString(),It->GetLightComponent()->Intensity);
 }
 APostProcessVolume* Grading=GetWorld()->SpawnActor<APostProcessVolume>();
 if(Grading)
 {
  Grading->bUnbound=true;
  Grading->Settings.bOverride_AmbientOcclusionIntensity=true;
  Grading->Settings.AmbientOcclusionIntensity=.8f;
  Grading->Settings.bOverride_AmbientOcclusionRadius=true;
  Grading->Settings.AmbientOcclusionRadius=120.f;
 }
 AActor* Atmosphere=OriginalSky ? nullptr : GetWorld()->SpawnActor<AActor>();
 if(Atmosphere)
 {
  USkyAtmosphereComponent* Component=NewObject<USkyAtmosphereComponent>(Atmosphere);
  Atmosphere->SetRootComponent(Component);
  Component->SetRayleighScatteringScale(1.f);
  Component->SetMieScatteringScale(.5f);
  Component->SetMieAnisotropy(.8f);
  Component->SetSkyLuminanceFactor(FLinearColor(1.1f,1.1f,1.1f));
  Component->RegisterComponent();
 }
 if(OriginalSky)
 {
  AActor* Dome=GetWorld()->SpawnActor<AActor>();
  UProceduralMeshComponent* Mesh=NewObject<UProceduralMeshComponent>(Dome);
  Dome->SetRootComponent(Mesh);
  Mesh->SetMobility(EComponentMobility::Movable);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCastShadow(false);
  Mesh->SetReceivesDecals(false);
  Mesh->RegisterComponent();
  TArray<FVector> Vertices,Normals;
  TArray<int32> Indices;
  TArray<FVector2D> UV;
  TArray<FLinearColor> Colors;
  TArray<FProcMeshTangent> Tangents;
  constexpr int32 Rings=32,Segments=128;
  constexpr float Radius=100000.f;
  for(int32 Ring=0;Ring<=Rings;++Ring)
  {
   const float Polar=static_cast<float>(Ring)/Rings*(PI*.5f+.025f);
   for(int32 Segment=0;Segment<=Segments;++Segment)
   {
    const float U=static_cast<float>(Segment)/Segments;
    const float Azimuth=U*2.f*PI;
    const FVector Direction(FMath::Sin(Polar)*FMath::Cos(Azimuth),FMath::Sin(Polar)*FMath::Sin(Azimuth),FMath::Cos(Polar));
    Vertices.Add(Direction*Radius);
    Normals.Add(-Direction);
    UV.Add(FVector2D(U,FMath::Min(1.f,Polar/(PI*.5f))));
    Colors.Add(FLinearColor::White);
    Tangents.Add(FProcMeshTangent(FVector(-FMath::Sin(Azimuth),FMath::Cos(Azimuth),0),false));
   }
  }
  for(int32 Ring=0;Ring<Rings;++Ring) for(int32 Segment=0;Segment<Segments;++Segment)
  {
   const int32 A=Ring*(Segments+1)+Segment,B=A+1,C=A+Segments+1,D=C+1;
   Indices.Append({A,C,B,B,C,D});
  }
  Mesh->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,Colors,Tangents,false);
  Mesh->SetMaterial(0,OriginalSky);
  UE_LOG(LogTemp,Display,TEXT("SCPOV_ORIGINAL_SKY_READY"));
 }
 AExponentialHeightFog* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>();
 if(Fog)
 {
  Fog->GetComponent()->SetFogDensity(.003f);
  Fog->GetComponent()->SetFogHeightFalloff(.25f);
  Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(.22f,.19f,.16f));
 }
 ASkyLight* Sky=GetWorld()->SpawnActor<ASkyLight>();
 if(Sky)
 {
  Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
  Sky->GetLightComponent()->SetIntensity(.75f);
  Sky->GetLightComponent()->SetLightColor(FLinearColor(.93f,.96f,1.f));
  Sky->GetLightComponent()->SetLowerHemisphereColor(FLinearColor(.12f,.14f,.18f));
  // The original sky dome is 1 km away; include it in the ambient capture.
  Sky->GetLightComponent()->SkyDistanceThreshold=50000.f;
  Sky->GetLightComponent()->SetRealTimeCapture(false);
  Sky->GetLightComponent()->RecaptureSky();
 }
 for(int32 Side=-1;Side<=1;Side+=2)
 {
  APointLight* Lamp=GetWorld()->SpawnActor<APointLight>(FVector(2200,Side*500.f,200),FRotator::ZeroRotator);
  if(Lamp) { Lamp->GetLightComponent()->SetMobility(EComponentMobility::Movable); CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetIntensity(12000); CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetAttenuationRadius(1400); CastChecked<UPointLightComponent>(Lamp->GetLightComponent())->SetLightColor(FLinearColor(.1f,.65f,1.f)); }
 }
}
void ASCPOVGameMode::BeginPlay()
{
 Super::BeginPlay();
 FParse::Value(FCommandLine::Get(),TEXT("SCPOVTestDuration="),RoundDuration);
 RoundDuration=FMath::Max(5.f,RoundDuration);
 bNoEnemies=FParse::Param(FCommandLine::Get(),TEXT("SCPOVNoEnemies"));
 bAutoExtract=FParse::Param(FCommandLine::Get(),TEXT("SCPOVAutoExtract"));
#if !UE_BUILD_SHIPPING
 bSmokeChecks=FParse::Param(FCommandLine::Get(),TEXT("SCPOVSmokeChecks"));
 bCaptureRequested=FParse::Param(FCommandLine::Get(),TEXT("SCPOVCapture"));
 bCaptureTour=FParse::Param(FCommandLine::Get(),TEXT("SCPOVCaptureTour"));
#endif
 BuildOutpost();
 UE_LOG(LogTemp,Display,TEXT("SCPOV_ROUND_STARTED duration=%.1f"),RoundDuration);
 if(ASCMarine* Pawn=Cast<ASCMarine>(UGameplayStatics::GetPlayerPawn(this,0))) Pawn->SetActorLocation(FVector(0,0,ASCPOVTerrain::HeightAt(0,0)+Pawn->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+8.f));
}
void ASCPOVGameMode::SpawnWave()
{
 Ultralisks.RemoveAll([](const TWeakObjectPtr<AActor>& Enemy){ const ASCZergling* Zerg=Cast<ASCZergling>(Enemy.Get()); return !Zerg || Zerg->GetHealth()<=0.f; });
 int32 Active=0;
 for(TActorIterator<ASCZergling> It(GetWorld());It;++It) if(It->GetHealth()>0.f) ++Active;
 int32 Count=FMath::Min(18-Active,3+static_cast<int32>(Elapsed/35));
 for(int32 Index=0;Index<Count;++Index)
 {
  float Angle=FMath::FRandRange(0,2*PI);
  FVector Position(FMath::Cos(Angle)*3900,FMath::Sin(Angle)*3900,0);
  float GroundZ=ASCPOVTerrain::HeightAt(Position.X,Position.Y);
  FHitResult GroundHit;
  FCollisionObjectQueryParams GroundObjects(ECC_WorldStatic);
  FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(EnemyGroundSpawn),true);
  if(GetWorld()->LineTraceSingleByObjectType(GroundHit,FVector(Position.X,Position.Y,3000),FVector(Position.X,Position.Y,-1000),GroundObjects,GroundQuery)) GroundZ=GroundHit.ImpactPoint.Z;
  const float HalfHeight=ASCZergling::StaticClass()->GetDefaultObject<ASCZergling>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  Position.Z=GroundZ+HalfHeight+8.f;
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
  if(ASCZergling* Enemy=GetWorld()->SpawnActor<ASCZergling>(ASCZergling::StaticClass(),Position,FRotator::ZeroRotator,Params))
  {
   int32 Species=0;
   if(Elapsed>=100.f && Index==0 && Ultralisks.Num()<2) { Species=2; Ultralisks.Add(Enemy); }
   else if(Elapsed>=45.f && (Index==1 || FMath::FRand()<.35f)) Species=1;
   Enemy->SetSpecies(Species);
  }
 }
}
void ASCPOVGameMode::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 TickSmokeChecks(DeltaSeconds);
 TickCaptureTour(DeltaSeconds);
 if(!IsRoundActive())
 {
  EndDelay+=DeltaSeconds;
  APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
  if(PC && EndDelay>1 && PC->WasInputKeyJustPressed(EKeys::Enter)) UGameplayStatics::OpenLevel(this,FName(*GetWorld()->GetName()));
  return;
 }
 Elapsed+=DeltaSeconds;
#if !UE_BUILD_SHIPPING
 if(bCaptureRequested && !bCaptureTaken && Elapsed>=20.f)
 {
  bCaptureTaken=true;
  FScreenshotRequest::RequestScreenshot(true);
  UE_LOG(LogTemp,Display,TEXT("SCPOV_CAPTURE_REQUESTED"));
 }
#endif
 if(!bNoEnemies && Elapsed>=NextWave) { SpawnWave(); NextWave=Elapsed+FMath::Max(5.f,12.f-Elapsed/30.f); }
 if(Elapsed>=RoundDuration && !Dropship)
 {
  Dropship=AddBlock(FVector(6500,0,1800),FVector(6,3,1.5f),FRotator::ZeroRotator,false,false);
  if(Dropship)
  {
   bool bOriginalDropship=false;
   if(USkeletalMesh* Original=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Imported/SC2/Medivac/Medivac.Medivac")))
   {
    const FBoxSphereBounds Bounds=Original->GetBounds();
    const float Scale=1000.f/FMath::Max(1.f,2.f*FMath::Max(Bounds.BoxExtent.X,Bounds.BoxExtent.Y));
    Dropship->SetActorScale3D(FVector::OneVector);
    if(UStaticMeshComponent* Block=Cast<UStaticMeshComponent>(Dropship->GetRootComponent())) Block->SetVisibility(false);
    USkeletalMeshComponent* Visual=NewObject<USkeletalMeshComponent>(Dropship);
    Visual->SetupAttachment(Dropship->GetRootComponent());
    Visual->SetSkeletalMesh(Original);
    Visual->SetRelativeScale3D(FVector(Scale));
    Visual->SetRelativeLocation(-Bounds.Origin*Scale);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Visual->SetCastShadow(true);
    Visual->bCastDynamicShadow=true;
    Visual->RegisterComponent();
    if(UAnimationAsset* Idle=LoadObject<UAnimationAsset>(nullptr,TEXT("/Game/Imported/SC2/Medivac/Stand.Stand"))) Visual->PlayAnimation(Idle,true);
    bOriginalDropship=true;
    UE_LOG(LogTemp,Display,TEXT("SCPOV_ASSET_MEDIVAC_ORIGINAL scale=%.3f"),Scale);
   }
   if(!bOriginalDropship) for(int32 Side=-1;Side<=1;Side+=2)
   {
    AActor* Wing=AddBlock(Dropship->GetActorLocation()+FVector(30,Side*300.f,20),FVector(4,4,.45f),FRotator::ZeroRotator,false,false);
    if(Wing) Wing->AttachToActor(Dropship,FAttachmentTransformRules::KeepWorldTransform);
    AActor* Pod=AddBlock(Dropship->GetActorLocation()+FVector(-100,Side*430.f,-20),FVector(4,1.2f,1.2f),FRotator::ZeroRotator,false,false);
    if(Pod) Pod->AttachToActor(Dropship,FAttachmentTransformRules::KeepWorldTransform);
   }
  }
 }
 if(Dropship)
 {
  const FVector Landing(2200,0,430);
  Dropship->SetActorLocation(FMath::VInterpConstantTo(Dropship->GetActorLocation(),Landing,DeltaSeconds,750));
  if(RoundState==0 && FVector::DistSquared(Dropship->GetActorLocation(),Landing)<100)
  {
   RoundState=1;
   UE_LOG(LogTemp,Display,TEXT("SCPOV_EXTRACTION_READY"));
   if(bAutoExtract) if(APawn* Pawn=UGameplayStatics::GetPlayerPawn(this,0)) Pawn->SetActorLocation(GetExtractionLocation());
  }
 }
 if(RoundState==1)
 {
  APawn* Pawn=UGameplayStatics::GetPlayerPawn(this,0);
  if(Pawn && FVector::Dist2D(Pawn->GetActorLocation(),GetExtractionLocation())<430) { RoundState=2; UE_LOG(LogTemp,Display,TEXT("SCPOV_VICTORY")); }
 }
}
void ASCPOVGameMode::NotifyPlayerDied() { if(IsRoundActive()) { RoundState=3; UE_LOG(LogTemp,Display,TEXT("SCPOV_DEFEAT")); } }
void ASCPOVGameMode::NotifyEnemyKilled() { if(IsRoundActive()) ++Kills; }

void ASCPOVGameMode::TickSmokeChecks(float DeltaSeconds)
{
#if !UE_BUILD_SHIPPING
 if(!bSmokeChecks || bSmokeFailed) return;
 SmokeElapsed+=DeltaSeconds;
 auto Check=[this](bool bCondition,const TCHAR* Detail)
 {
  if(!bCondition)
  {
   bSmokeFailed=true;
   UE_LOG(LogTemp,Error,TEXT("SCPOV_SMOKE_FAIL %s"),Detail);
   FPlatformMisc::RequestExitWithStatus(false,1);
  }
  return bCondition;
 };
 if(!Check(SmokeElapsed<45.f,TEXT("timeout waiting for checks and successful extraction"))) return;
 if(!Check(RoundState!=3,TEXT("unexpected player defeat"))) return;
 ASCMarine* Marine=Cast<ASCMarine>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!bSmokeStarted)
 {
  if(!Marine || !Marine->GetController() || SmokeElapsed<.2f) return;
  APlayerController* InputPC=Cast<APlayerController>(Marine->GetController());
  if(!Check(InputPC!=nullptr,TEXT("smoke requires local player controller"))) return;
  auto Key=[&](const FKey& PhysicalKey,EInputEvent Event)
  {
   InputPC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),PhysicalKey,Event,0));
  };
  if(SmokeInputStage==0)
  {
   SmokeInputHealth=Marine->GetHealth();
   SmokeInputAmmo=Marine->GetAmmo();
   SmokeInputPosition=Marine->GetActorLocation();
   SmokeInputStartedAt=GetWorld()->GetTimeSeconds();
   InputPC->SetControlRotation(FRotator(-5,0,0));
   Key(EKeys::F,IE_Pressed); Key(EKeys::F,IE_Released);
   Key(EKeys::W,IE_Pressed); Key(EKeys::LeftMouseButton,IE_Pressed);
   SmokeInputStage=1;
   return; // Real PlayerInput processing and CharacterMovement run in following frames.
  }
  if(SmokeInputStage==1)
  {
   if(GetWorld()->GetTimeSeconds()-SmokeInputStartedAt<.4) return;
   Key(EKeys::W,IE_Released); Key(EKeys::LeftMouseButton,IE_Released);
   Key(EKeys::F,IE_Pressed); Key(EKeys::F,IE_Released); // Physical repeated activation must not stack.
   SmokeInputStage=2;
   return;
  }
  const float Moved=FVector::Dist2D(SmokeInputPosition,Marine->GetActorLocation());
  if(!Check(Moved>=30.f,TEXT("physical W input must move the pawn at least 30cm"))) return;
  if(!Check(Marine->GetAmmo()<SmokeInputAmmo,TEXT("physical mouse fire input must consume ammo"))) return;
  const float BeforeHealth=SmokeInputHealth;
  const float StimHealth=Marine->GetHealth();
  const float StimRemaining=Marine->GetStimTimeRemaining();
  if(!Check(FMath::IsNearlyEqual(StimHealth,BeforeHealth-10.f) && StimRemaining>0.f && FMath::IsNearlyEqual(Marine->GetCharacterMovement()->MaxWalkSpeed,630.f),TEXT("stim must cost 10 HP and increase speed"))) return;
  Marine->ActivateStim();
  if(!Check(FMath::IsNearlyEqual(Marine->GetHealth(),StimHealth) && Marine->GetStimTimeRemaining()<=StimRemaining+.01f,TEXT("repeated stim must not stack or charge health again"))) return;
  SmokeStimStartedAt=SmokeInputStartedAt;
  UE_LOG(LogTemp,Display,TEXT("SCPOV_SMOKE_INPUT_OK W_moved_cm=%.1f ammo_used=%d F_health_cost=%.1f"),Moved,SmokeInputAmmo-Marine->GetAmmo(),BeforeHealth-StimHealth);
  FActorSpawnParameters Params;
  Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  ASCZergling* Target=GetWorld()->SpawnActor<ASCZergling>(ASCZergling::StaticClass(),FVector(6500,6000,ASCPOVTerrain::HeightAt(6500,6000)+180.f),FRotator::ZeroRotator,Params);
  if(!Check(Target!=nullptr,TEXT("could not spawn damage target"))) return;
  Target->SetSpecies(0);
  SmokeCorpse=Target;
  const int32 BeforeKills=Kills;
  const int32 BeforeMarineKills=Marine->GetKills();
  FDamageEvent DamageEvent;
  for(TActorIterator<ASCFirebat> Ally(GetWorld());Ally;++Ally)
  {
   if(!Check(Ally->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block,TEXT("ally must block shots"))) return;
   if(!Check(Ally->TakeDamage(25,DamageEvent,Marine->GetController(),Marine)==25 && Ally->TakeDamage(9,DamageEvent,nullptr,Target)==9,TEXT("player and creature damage"))) return;
   Ally->TakeDamage(1000,DamageEvent,nullptr,Ally->IsA<ASCRifleAlly>()?static_cast<AActor*>(Target):static_cast<AActor*>(Marine));
   if(!Check(Ally->GetHealth()==0 && !Ally->GetActorEnableCollision() && Kills==BeforeKills,TEXT("ally death must not score"))) return;
  }
  Target->TakeDamage(1000.f,DamageEvent,Marine->GetController(),Marine);
  if(!Check(Kills==BeforeKills+1 && Marine->GetKills()==BeforeMarineKills+1,TEXT("lethal damage must award exactly one kill"))) return;
  if(!Check(IsValid(Target) && Target->GetHealth()==0.f && !Target->GetActorEnableCollision(),TEXT("corpse must remain without blocking collision"))) return;
  Target->TakeDamage(1000.f,DamageEvent,Marine->GetController(),Marine);
  if(!Check(Kills==BeforeKills+1 && Marine->GetKills()==BeforeMarineKills+1,TEXT("corpse damage must not award another kill"))) return;
  ASCZergling* Hydra=GetWorld()->SpawnActor<ASCZergling>(ASCZergling::StaticClass(),FVector(6200,6000,ASCPOVTerrain::HeightAt(6200,6000)+180.f),FRotator::ZeroRotator,Params);
  ASCZergling* Ultra=GetWorld()->SpawnActor<ASCZergling>(ASCZergling::StaticClass(),FVector(5900,6000,ASCPOVTerrain::HeightAt(5900,6000)+200.f),FRotator::ZeroRotator,Params);
  bool bSpeciesValid=Hydra && Ultra;
  if(Hydra) { Hydra->SetSpecies(1); bSpeciesValid=bSpeciesValid && Hydra->GetSpecies()==1 && FMath::IsNearlyEqual(Hydra->GetHealth(),110.f); Hydra->Destroy(); }
  if(Ultra) { Ultra->SetSpecies(2); bSpeciesValid=bSpeciesValid && Ultra->GetSpecies()==2 && FMath::IsNearlyEqual(Ultra->GetHealth(),600.f); Ultra->Destroy(); }
  if(!Check(bSpeciesValid,TEXT("hydralisk and ultralisk species/health mismatch"))) return;
  if(!Check(Kills==BeforeKills+1,TEXT("test actor cleanup must not award kills"))) return;
  bSmokeStarted=true;
  UE_LOG(LogTemp,Display,TEXT("SCPOV_SMOKE_INITIAL_CHECKS_OK"));
 }
 if(!bSmokePassed && GetWorld()->GetTimeSeconds()-SmokeStimStartedAt>=8.2)
 {
  if(!Check(Marine && Marine->GetStimTimeRemaining()<=0.f && FMath::IsNearlyEqual(Marine->GetCharacterMovement()->MaxWalkSpeed,420.f),TEXT("stim expiration must restore normal movement speed"))) return;
  if(!Check(SmokeCorpse.IsValid() && SmokeCorpse->GetHealth()==0.f && !SmokeCorpse->IsActorTickEnabled(),TEXT("settled corpse must persist after eight seconds"))) return;
  bSmokePassed=true;
  UE_LOG(LogTemp,Display,TEXT("SCPOV_SMOKE_PASS input_W_mouse_F stim damage kills species expiration"));
 }
 if(RoundState==2 && bSmokePassed)
 {
  UE_LOG(LogTemp,Display,TEXT("SCPOV_SMOKE_EXIT_SUCCESS"));
  bSmokeChecks=false;
  FPlatformMisc::RequestExitWithStatus(false,0);
 }
#endif
}

void ASCPOVGameMode::TickCaptureTour(float DeltaSeconds)
{
#if !UE_BUILD_SHIPPING
 if(!bCaptureTour) return;
 CaptureTourElapsed+=DeltaSeconds;
 ASCMarine* Marine=Cast<ASCMarine>(UGameplayStatics::GetPlayerPawn(this,0));
 APlayerController* PC=UGameplayStatics::GetPlayerController(this,0);
 if(!Marine || !PC) return;
 auto View=[&](float X,float Y,float Pitch,float Yaw)
 {
  const float Z=ASCPOVTerrain::HeightAt(X,Y)+Marine->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+8.f;
  Marine->SetActorLocation(FVector(X,Y,Z),false,nullptr,ETeleportType::TeleportPhysics);
  Marine->GetCharacterMovement()->StopMovementImmediately();
  Marine->GetCharacterMovement()->DisableMovement();
  Marine->SetActorRotation(FRotator(0,Yaw,0));
  PC->SetControlRotation(FRotator(Pitch,Yaw,0));
  PC->SetIgnoreMoveInput(true);
  PC->SetIgnoreLookInput(true);
 };
 auto Capture=[&](const TCHAR* Name)
 {
  const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Screenshots")));
  IFileManager::Get().MakeDirectory(*Directory,true);
  const FString Filename=FPaths::Combine(Directory,Name);
  FScreenshotRequest::RequestScreenshot(Filename,true,false);
  UE_LOG(LogTemp,Display,TEXT("SCPOV_TOUR_CAPTURE %s"),*Filename);
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("SCPOVCombatCapture")))
 {
  if(CaptureTourStage==0 && CaptureTourElapsed>=1.f)
  {
   View(650,-1100,-9,150);
   FActorSpawnParameters Params; Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   for(int32 I=0;I<5;++I)
   {
    float X=I==4?850.f:200.f+I*90.f, Y=I==4?200.f:-570.f+I*80.f;
    auto* Z=GetWorld()->SpawnActor<ASCZergling>(ASCZergling::StaticClass(),FVector(X,Y,ASCPOVTerrain::HeightAt(X,Y)+110.f),FRotator::ZeroRotator,Params);
    if(Z) Z->SetSpecies(I==4?1:0);
   }
   ++CaptureTourStage;
  }
  else if(CaptureTourStage==1 && CaptureTourElapsed>=2.f) { Capture(TEXT("combat_flames.png")); ++CaptureTourStage; }
  else if(CaptureTourStage==2 && CaptureTourElapsed>=3.f) { Capture(TEXT("combat_acid.png")); ++CaptureTourStage; }
  else if(CaptureTourStage==3 && CaptureTourElapsed>=5.f) { Capture(TEXT("combat_corpses.png")); ++CaptureTourStage; }
  else if(CaptureTourStage==4 && CaptureTourElapsed>=6.f) { bCaptureTour=false; FPlatformMisc::RequestExitWithStatus(false,0); }
  return;
 }
 switch(CaptureTourStage)
 {
  case 0: if(CaptureTourElapsed>=2.f) { View(0,0,-8,0); ++CaptureTourStage; } break;
  case 1: if(CaptureTourElapsed>=5.f) { Capture(TEXT("tour_outpost.png")); ++CaptureTourStage; } break;
  case 2: if(CaptureTourElapsed>=7.f) { View(350,1100,-5,-150); ++CaptureTourStage; } break;
  case 3: if(CaptureTourElapsed>=9.f) { Capture(TEXT("tour_bunker.png")); ++CaptureTourStage; } break;
  case 4: if(CaptureTourElapsed>=11.f) { View(350,-1000,-6,170); ++CaptureTourStage; } break;
  case 5: if(CaptureTourElapsed>=13.f) { Capture(TEXT("tour_firebat.png")); ++CaptureTourStage; } break;
  case 6: if(CaptureTourElapsed>=15.f)
  {
   bCaptureTour=false;
   UE_LOG(LogTemp,Display,TEXT("SCPOV_TOUR_COMPLETE"));
   FPlatformMisc::RequestExitWithStatus(false,0);
  } break;
 }
#endif
}
