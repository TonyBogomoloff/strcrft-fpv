#include "SCPOVHUD.h"
#include "SCPOVGameMode.h"
#include "SCMarine.h"
#include "SCFirebat.h"
#include "SCZergling.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
void ASCPOVHUD::DrawHUD()
{
 Super::DrawHUD();
 if(!Canvas || !GEngine) return;
 ASCPOVGameMode* GM=Cast<ASCPOVGameMode>(UGameplayStatics::GetGameMode(this));
 ASCMarine* Marine=Cast<ASCMarine>(GetOwningPawn());
 if(!GM) return;
 const float W=Canvas->ClipX,H=Canvas->ClipY;
 const float UI=FMath::Clamp(FMath::Min(W/1280.f,H/720.f),.65f,2.f);
 const float Margin=20.f*UI;
 const FLinearColor Cyan(.35f,.86f,1.f), White(.94f,.96f,.98f), Muted(.70f,.77f,.82f);
 const FLinearColor Panel(.018f,.028f,.04f,.84f);
 UFont* Font=GEngine->GetLargeFont();
 float GlyphW=0.f,GlyphH=0.f;
 GetTextSize(TEXT("Ag"),GlyphW,GlyphH,Font,1.f);
 // Request actual pixel height rather than assuming a particular engine font size.
 auto FontScale=[&](float Pixels) { return FMath::Max(12.f,Pixels*UI)/FMath::Max(1.f,GlyphH); };
 auto Label=[&](const FString& Text,float X,float Y,FLinearColor Color,float Pixels=18.f)
 {
  const float Scale=FontScale(Pixels);
  DrawText(Text,FLinearColor(0,0,0,.8f),X+1,Y+1,Font,Scale,false);
  DrawText(Text,Color,X,Y,Font,Scale,false);
 };
 auto CenterLabel=[&](const FString& Text,float Y,FLinearColor Color,float Pixels)
 {
  float TextW=0.f,TextH=0.f;
  GetTextSize(Text,TextW,TextH,Font,FontScale(Pixels));
  Label(Text,(W-TextW)*.5f,Y,Color,Pixels);
 };
 FVector Eye;
 FRotator View;
 PlayerOwner->GetPlayerViewPoint(Eye,View);
 auto UnitBar=[&](auto* Unit,float Height)
 {
  if(Unit->GetHealth()<=0) return;
  const FVector Pos=Unit->GetActorLocation();
  const FVector Top=Pos+FVector(0,0,Height-Unit->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+18);
  FVector2D Screen;
  if(!PlayerOwner->ProjectWorldLocationToScreen(Top,Screen,true) ||
     Screen.X<0 || Screen.X>W || Screen.Y<8 || Screen.Y>H) return;
  FHitResult Hit;
  FCollisionQueryParams Query(NAME_None,false,Marine);
  if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,Pos,ECC_Visibility,Query) && Hit.GetActor()!=Unit) return;
  const float Width=FMath::Clamp(65000.f/float(FVector::Dist(Eye,Pos)),36.f,90.f)*UI;
  const float X=Screen.X-Width*.5f,Y=Screen.Y-6*UI;
  const float HP=Unit->GetHealth()/Unit->GetMaxHealth();
  DrawRect(FLinearColor(.005,.012,.008,.94),X-1,Y-1,Width+2,6*UI+2);
  DrawRect(FLinearColor(.03,.93,.12),X,Y,Width*HP,6*UI);
  DrawRect(FLinearColor(.39,1,.46),X,Y,Width*HP,1.f);
  for(int N=1;N<10;++N) DrawRect(FLinearColor(0,0,0,.8),X+Width*N/10,Y,1,6*UI);
 };
 for(TActorIterator<ASCZergling> It(GetWorld());It;++It)
  UnitBar(*It,It->GetSpecies()==2?320.f:It->GetSpecies()==1?175.f:85.f);
 for(TActorIterator<ASCFirebat> It(GetWorld());It;++It) UnitBar(*It,190.f);
 const int32 Seconds=FMath::Max(0,FMath::CeilToInt(GM->GetTimeRemaining()));
 DrawRect(Panel,Margin,Margin,440.f*UI,103.f*UI);
 DrawRect(Cyan,Margin,Margin,3.f*UI,103.f*UI);
 Label(TEXT("OUTPOST // LAST STAND"),Margin+15.f*UI,Margin+10.f*UI,Cyan,20.f);
 Label(FString::Printf(TEXT("EVAC  %02d:%02d    KILLS  %d"),Seconds/60,Seconds%60,GM->GetKills()),Margin+15.f*UI,Margin+40.f*UI,White,21.f);
 const FString Objective=GM->GetRoundState()==1 ? TEXT("REACH THE BLUE EXTRACTION PAD") : Seconds==0 ? TEXT("DROPSHIP INBOUND - KEEP PAD CLEAR") : TEXT("HOLD UNTIL EVACUATION");
 Label(Objective,Margin+15.f*UI,Margin+76.f*UI,Cyan,15.f);
 int32 Allies=0;
 for(TActorIterator<ASCFirebat> It(GetWorld());It;++It) if(It->GetHealth()>0) ++Allies;
 const float SquadX=W-Margin-250.f*UI;
 DrawRect(Panel,SquadX,Margin,250.f*UI,65.f*UI);
 Label(FString::Printf(TEXT("ALLIES  %d / 3"),Allies),SquadX+14.f*UI,Margin+10.f*UI,White,18.f);
 Label(Marine?Marine->GetUnitLabel():TEXT("BUNKER // WEST"),SquadX+14.f*UI,Margin+38.f*UI,Muted,15.f);
 if(Marine)
 {
  const float BottomY=H-140.f*UI;
  DrawRect(Panel,Margin,BottomY,300.f*UI,95.f*UI);
  const FLinearColor HealthColor=Marine->GetHealth()<Marine->GetMaxHealth()*.3f?FLinearColor(1,.25f,.18f):Cyan;
  Label(FString::Printf(TEXT("HEALTH  %03d"),FMath::RoundToInt(Marine->GetHealth())),Margin+15.f*UI,BottomY+10.f*UI,HealthColor,21.f);
  DrawRect(FLinearColor(.12f,.16f,.19f,1.f),Margin+15.f*UI,BottomY+40.f*UI,270.f*UI,5.f*UI);
  DrawRect(HealthColor,Margin+15.f*UI,BottomY+40.f*UI,270.f*UI*FMath::Clamp(Marine->GetHealth()/Marine->GetMaxHealth(),0.f,1.f),5.f*UI);
  Label(Marine->IsReloading()?TEXT("AMMO  RELOADING..."):FString::Printf(TEXT("%s  %02d / %03d"),Marine->GetUnitType()==1?TEXT("FUEL"):Marine->GetUnitType()==2?TEXT("SHELLS"):TEXT("AMMO"),Marine->GetAmmo(),Marine->GetReserveAmmo()),Margin+15.f*UI,BottomY+58.f*UI,White,22.f);
  const float StimX=Margin+314.f*UI;
  DrawRect(Panel,StimX,BottomY,270.f*UI,95.f*UI);
  const float Stim=Marine->GetStimTimeRemaining(), Cooldown=Marine->GetStimCooldownRemaining();
  const FString StimText=Marine->GetUnitType()==2?(Marine->IsReloading()?TEXT("CANNON LOADING"):TEXT("CANNON READY")):Stim>0?FString::Printf(TEXT("STIM ACTIVE  %.1fs"),Stim):Cooldown>0?FString::Printf(TEXT("STIM COOLDOWN  %.0fs"),Cooldown):TEXT("[F] STIM READY");
  Label(StimText,StimX+15.f*UI,BottomY+12.f*UI,Stim>0?FLinearColor(1,.58f,.12f):Cyan,19.f);
  Label(Marine->GetUnitType()==2?TEXT("MOUSE AIMS TURRET"):Stim>0?TEXT("SPEED + FIRE RATE BOOST"):TEXT("8s BOOST  /  COST 10 HP"),StimX+15.f*UI,BottomY+57.f*UI,Muted,15.f);
 }
 // Dedicated footer is below both status panels, with a safe bottom margin.
 const float FooterY=H-32.f*UI;
 DrawRect(FLinearColor(.01f,.018f,.025f,.75f),Margin,FooterY-3.f*UI,W-Margin*2.f,28.f*UI);
 CenterLabel(Marine && Marine->GetUnitType()==2?TEXT("W/S DRIVE   A/D HULL   MOUSE TURRET   LMB FIRE   R LOAD   V CAMERA   WHEEL ZOOM"):
  TEXT("WASD MOVE   LMB FIRE   R RELOAD   F STIM   SHIFT RUN   SPACE JUMP   V CAMERA   WHEEL ZOOM"),FooterY,Muted,14.f);
 CenterLabel(TEXT("[1] MARINE     [2] FIREBAT     [3] SIEGE TANK"),H-170.f*UI,Cyan,17.f);
 if(Marine && Marine->HasUnitSwitchWarning()) CenterLabel(TEXT("NOT ENOUGH ROOM TO CHANGE UNIT"),H*.3f,FLinearColor(1,.55,.15),20.f);
 if(GM->IsRoundActive())
 {
  FVector2D Aim(W/2,H/2);
  if(Marine && Marine->IsTopDown())
  {
   PlayerOwner->ProjectWorldLocationToScreen(Marine->GetAimMarker(),Aim,true);
   FVector2D Origin;
   if(PlayerOwner->ProjectWorldLocationToScreen(Marine->GetActorLocation(),Origin,true))
    DrawLine(Origin.X,Origin.Y,Aim.X,Aim.Y,FLinearColor(.35f,.86f,1.f,.4f),1.f);
  }
  const float Arm=12.f*UI,Gap=4.f*UI;
  DrawLine(Aim.X-Arm,Aim.Y,Aim.X-Gap,Aim.Y,Cyan,1.5f); DrawLine(Aim.X+Gap,Aim.Y,Aim.X+Arm,Aim.Y,Cyan,1.5f);
  DrawLine(Aim.X,Aim.Y-Arm,Aim.X,Aim.Y-Gap,Cyan,1.5f); DrawLine(Aim.X,Aim.Y+Gap,Aim.X,Aim.Y+Arm,Cyan,1.5f);
  if(GM->GetRoundState()==1 && Marine)
  {
   const int32 Distance=FMath::RoundToInt(FVector::Dist2D(Marine->GetActorLocation(),GM->GetExtractionLocation())/100.f);
   CenterLabel(FString::Printf(TEXT("EXTRACTION  %dm  // EAST PAD"),Distance),H*.25f,Cyan,22.f);
  }
 }
 else
 {
  DrawRect(FLinearColor(.015f,.02f,.03f,.92f),0,H*.34f,W,H*.32f);
  CenterLabel(GM->GetRoundState()==2?TEXT("EXTRACTION COMPLETE"):TEXT("UNIT DOWN"),H*.39f,GM->GetRoundState()==2?Cyan:FLinearColor(1,.25f,.2f),34.f);
  CenterLabel(FString::Printf(TEXT("%d HOSTILES ELIMINATED"),GM->GetKills()),H*.48f,White,22.f);
  CenterLabel(TEXT("PRESS ENTER TO REDEPLOY"),H*.56f,Cyan,20.f);
 }
}
