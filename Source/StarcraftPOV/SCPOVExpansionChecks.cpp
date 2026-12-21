#include "SCPOVGameMode.h"
#include "SCZergling.h"
#include "SCMarine.h"
#include "SCFirebat.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DamageEvents.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

void ASCPOVGameMode::TickExpansion(float Dt)
{
#if !UE_BUILD_SHIPPING
 const bool Capture=FParse::Param(FCommandLine::Get(),TEXT("SCPOVExpansionCapture"));
 if(!Capture && !FParse::Param(FCommandLine::Get(),TEXT("SCPOVExpansionChecks"))) return;
 ExpansionTime+=Dt; ExpansionTotal+=Dt;
 auto Check=[&](bool Ok,const TCHAR* Message)
 {
  if(!Ok) { UE_LOG(LogTemp,Error,TEXT("SCPOV_EXPANSION_FAIL %s stage=%d"),Message,ExpansionStage);FPlatformMisc::RequestExitWithStatus(false,1); }
  return Ok;
 };
 if(!Check(ExpansionTotal<50.f,TEXT("timeout"))) return;
 auto* P=Cast<ASCMarine>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!P || !P->GetController()) return;
 auto* PC=Cast<APlayerController>(P->GetController());
 auto Next=[&]() { ++ExpansionStage;ExpansionTime=0; };
 auto Spawn=[&](int Type,FVector Pos)
 {
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Z=GetWorld()->SpawnActor<ASCZergling>(Pos,FRotator(0,180,0),Params);Z->SetSpecies(Type);return Z;
 };
 if(Capture)
 {
  auto View=[&](FVector Pos,FVector Aim)
  {
   auto* C=GetWorld()->SpawnActor<ACameraActor>(Pos,(Aim-Pos).Rotation());C->GetCameraComponent()->SetFieldOfView(65);PC->SetViewTarget(C);
  };
  if(ExpansionStage==0 && ExpansionTime>1)
  {
   bNoEnemies=true; View(FVector(3900,-5300,5200),FVector(-400,0,100));Next();
  }
  else if(ExpansionStage==1 && ExpansionTime>2) { FScreenshotRequest::RequestScreenshot(TEXT("expansion_base_overview.png"),false,false);Next(); }
  else if(ExpansionStage==2 && ExpansionTime>.5) { View(FVector(700,-1050,215),FVector(-1500,100,300));Next(); }
  else if(ExpansionStage==3 && ExpansionTime>2) { FScreenshotRequest::RequestScreenshot(TEXT("expansion_base_ground.png"),false,false);Next(); }
  else if(ExpansionStage==4 && ExpansionTime>.5)
  {
   for(TActorIterator<ASCFirebat> It(GetWorld());It;++It) It->SetActorTickEnabled(false);
   P->GetCharacterMovement()->DisableMovement();P->SetActorLocation(FVector(850,0,105));
   auto* R=Spawn(3,FVector(1500,-120,70));auto* B=Spawn(4,FVector(1450,190,50));
   R->SetActorTickEnabled(false);B->SetActorTickEnabled(false);
   R->GetCharacterMovement()->DisableMovement();B->GetCharacterMovement()->DisableMovement();
   for(auto* Z:{R,B}) { const FString Name=Z==R?TEXT("Roach"):TEXT("Baneling");const FString Path=TEXT("/Game/Imported/SC2/")+Name+TEXT("/Stand.Stand");Z->GetMesh()->PlayAnimation(LoadObject<UAnimSequence>(nullptr,*Path),true); }
   View(FVector(850,-650,400),FVector(1475,0,85));Next();
  }
  else if(ExpansionStage==5 && ExpansionTime>2) { FScreenshotRequest::RequestScreenshot(TEXT("expansion_new_zerg.png"),false,false);Next(); }
  else if(ExpansionStage==6 && ExpansionTime>1) { UE_LOG(LogTemp,Display,TEXT("SCPOV_EXPANSION_CAPTURE_PASS"));FPlatformMisc::RequestExitWithStatus(false,0); }
  return;
 }
 if(ExpansionStage==0 && ExpansionTime>.5)
 {
  bNoEnemies=true;
  for(TActorIterator<ASCFirebat> It(GetWorld());It;++It) It->Destroy();
  for(const TCHAR* Name:{TEXT("Commandcenter"),TEXT("Factory"),TEXT("Engineeringbay"),TEXT("Roach"),TEXT("Baneling")})
  {
   const FString Folder=FString::Printf(TEXT("/Game/Imported/SC2/%s/"),Name);
   auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*(Folder+Name+TEXT(".")+Name));
   auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Stand.Stand")));
   if(!Check(Mesh && Clip && Clip->GetSkeleton()==Mesh->GetSkeleton(),TEXT("expansion mesh/animation missing"))) return;
  }
  // Tank-sized sweeps exercise real structure collision along the combat and service lanes.
  FCollisionObjectQueryParams O(ECC_WorldStatic);FCollisionQueryParams Q(SCENE_QUERY_STAT(BaseTankRoute),false,P);FHitResult Hit;
  for(int Side:{-1,1}) if(!Check(!GetWorld()->SweepSingleByObjectType(Hit,FVector(-2700,Side*850,245),FVector(1550,Side*850,245),FQuat::Identity,O,FCollisionShape::MakeSphere(230),Q),TEXT("tank service lane obstructed"))) return;
  if(!Check(!GetWorld()->SweepSingleByObjectType(Hit,FVector(500,0,260),FVector(2200,0,260),FQuat::Identity,O,FCollisionShape::MakeSphere(230),Q),TEXT("extraction route obstructed"))) return;
  P->SetActorLocation(FVector(550,0,100));P->GetCharacterMovement()->DisableMovement();
  ExpansionEnemy=Spawn(3,FVector(1250,0,70));FDamageEvent E;
  const float Damage=ExpansionEnemy->TakeDamage(100,E,P->GetController(),P);
  if(!Check(FMath::IsNearlyEqual(Damage,70.f) && FMath::IsNearlyEqual(ExpansionEnemy->GetHealth(),110.f),TEXT("roach armor"))) return;
  ExpansionHealth=P->GetHealth();Next();
 }
 else if(ExpansionStage==1 && P->GetHealth()<ExpansionHealth)
 {
  if(!Check(ExpansionEnemy.IsValid() && ExpansionEnemy->GetAttackEventCount()>0 && FMath::IsNearlyEqual(ExpansionHealth-P->GetHealth(),20.f),TEXT("roach acid damage"))) return;
  ExpansionEnemy->Destroy();for(TActorIterator<ASCSpine> It(GetWorld());It;++It) It->Destroy();
  ExpansionEnemy=Spawn(4,FVector(670,0,50));ExpansionHealth=P->GetHealth();Next();
 }
 else if(ExpansionStage==2 && ExpansionEnemy.IsValid() && ExpansionEnemy->IsArmed())
 {
  FDamageEvent E;ExpansionEnemy->TakeDamage(10000,E,P->GetController(),P);ExpansionKills=Kills;Next();
 }
 else if(ExpansionStage==3 && ExpansionTime>1.f)
 {
  if(!Check(P->GetHealth()==ExpansionHealth && Kills==ExpansionKills && ExpansionEnemy->IsDying(),TEXT("killed baneling must cancel fuse"))) return;
  ExpansionEnemy->Destroy();ExpansionEnemy=Spawn(4,FVector(670,0,50));
  ExpansionCoveredAlly=GetWorld()->SpawnActor<ASCFirebat>(FVector(670,270,100),FRotator::ZeroRotator);
  ExpansionCoveredAlly->SetActorTickEnabled(false);ExpansionCoveredAlly->GetCharacterMovement()->DisableMovement();
  ExpansionAllyHealth=ExpansionCoveredAlly->GetHealth();
  ExpansionCover=AddBlock(FVector(670,140,110),FVector(2,.2,2.2),FRotator::ZeroRotator);
  Next();
 }
 else if(ExpansionStage==4 && P->GetHealth()<ExpansionHealth)
 {
  if(!Check(Kills==ExpansionKills && P->GetHealth()>0,TEXT("suicide must not award a kill"))) return;
  if(!Check(ExpansionCoveredAlly.IsValid() && ExpansionCoveredAlly->GetHealth()==ExpansionAllyHealth,TEXT("acid blast must respect solid cover"))) return;
  ExpansionCoveredAlly->Destroy();ExpansionCover->Destroy();
  ExpansionHealth=P->GetHealth();ExpansionEnemy=Spawn(4,FVector(670,0,50));Next();
 }
 else if(ExpansionStage==5 && ExpansionEnemy.IsValid() && ExpansionEnemy->IsArmed())
 { RoundState=2;Next(); }
 else if(ExpansionStage==6 && ExpansionTime>1.f)
 {
  if(!Check(ExpansionEnemy.IsValid() && !ExpansionEnemy->IsArmed() && P->GetHealth()==ExpansionHealth,TEXT("round end must cancel fuse"))) return;
  UE_LOG(LogTemp,Display,TEXT("SCPOV_EXPANSION_PASS assets tank_routes roach_armor acid baneling_fuse death_cancel suicide_credit cover round_end"));FPlatformMisc::RequestExitWithStatus(false,0);
 }
#endif
}
