#include "SCPOVGameMode.h"
#include "SCPOVTerrain.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

void ASCPOVGameMode::BuildOutpostDetails()
{
 // Shared instance batches keep the industrial dressing affordable on integrated GPUs.
 AActor* Site=GetWorld()->SpawnActor<AActor>();
 USceneComponent* Root=NewObject<USceneComponent>(Site); Site->SetRootComponent(Root); Root->RegisterComponent();
 auto Batch=[&](FLinearColor Color,float Glow=0.f,bool Collision=false)
 {
  auto* M=NewObject<UInstancedStaticMeshComponent>(Site);M->SetupAttachment(Root);
  M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype"));
  auto* Mat=UMaterialInstanceDynamic::Create(Base,Site);Mat->SetVectorParameterValue(TEXT("Tint"),Color);Mat->SetScalarParameterValue(TEXT("Glow"),Glow);M->SetMaterial(0,Mat);
  M->SetCollisionEnabled(Collision?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
  M->SetCollisionObjectType(ECC_WorldStatic);M->SetCollisionResponseToAllChannels(ECR_Block);M->SetCastShadow(Glow==0.f);M->RegisterComponent();return M;
 };
 auto* Asphalt=Batch(FLinearColor(.038,.045,.049));
 auto* Concrete=Batch(FLinearColor(.18,.20,.21));
 auto* Steel=Batch(FLinearColor(.09,.13,.16));
 auto* Cargo=Batch(FLinearColor(.24,.09,.045),0,true);
 auto* Yellow=Batch(FLinearColor(.68,.42,.055));
 auto* White=Batch(FLinearColor(.58,.65,.66));
 auto* Cyan=Batch(FLinearColor(.12,.65,1),2.5f);
 auto* Amber=Batch(FLinearColor(1,.32,.035),2.f);
 auto Box=[](UInstancedStaticMeshComponent* M,FVector P,FVector Size,float Yaw=0.f)
 { M->AddInstance(FTransform(FRotator(0,Yaw,0),P,Size/100.f)); };
 auto Road=[&](float X,float Y,float SX,float SY)
 {
  Box(Concrete,FVector(X,Y,1),FVector(SX+30,SY+30,2));
  Box(Asphalt,FVector(X,Y,2.5),FVector(SX,SY,2));
 };
 Road(-350,-850,5100,650);Road(-350,850,5100,650);
 Road(550,0,800,2300);Road(1325,0,1550,650);
 // Broken lane markings and concrete expansion joints, not oversized luminous strips.
 for(int X=-2700;X<2100;X+=280) for(int Side:{-1,1})
 {
  Box(Yellow,FVector(X,Side*850,4),FVector(110,9,1));
  for(int Edge:{-1,1}) Box(White,FVector(X,Side*850+Edge*302,4),FVector(260,5,1));
 }
 for(int X=250;X<1700;X+=250) Box(Yellow,FVector(X,0,4),FVector(95,9,1));
 auto Apron=[&](float X,float Y,float SX,float SY)
 {
  Box(Concrete,FVector(X,Y,.5),FVector(SX,SY,2));
  for(float DX=-SX/2;DX<SX/2;DX+=220) Box(Steel,FVector(X+DX,Y,2),FVector(2,SY,1));
  for(float DY=-SY/2;DY<SY/2;DY+=220) Box(Steel,FVector(X,Y+DY,2),FVector(SX,2,1));
  for(int I=0;I<8;++I) Box(Yellow,FVector(X-SX*.4f+I*SX*.1f,Y-SY*.5f+20,3),FVector(35,65,1),-35);
 };
 Apron(-2500,0,1330,1170);Apron(-600,1580,1140,840);Apron(1000,-1700,980,780);
 Apron(-1500,-1450,1020,650);Apron(-2200,1400,740,570);
 // Loading area: ribbed shipping containers, corner frames and separate small pallets.
 for(int I=0;I<3;++I)
 {
  const float X=2100+I*300,Y=1550;
  Box(Cargo,FVector(X,Y,105),FVector(235,500,210));
  for(int Side:{-1,1})
  {
   Box(Steel,FVector(X+Side*114,Y,212),FVector(10,510,12));
   for(int End:{-1,1}) Box(Steel,FVector(X+Side*114,Y+End*245,108),FVector(12,12,216));
   for(int Rib=0;Rib<9;++Rib) Box(Steel,FVector(X+Side*119,Y-220+Rib*55,110),FVector(5,8,178));
   Box(White,FVector(X+Side*55,Y-253,155),FVector(65,2,14));
  }
 }
 for(int I=0;I<5;++I)
 {
  const float X=2250+(I%3)*130,Y=-1550+(I/3)*130;
  Box(Steel,FVector(X,Y,12),FVector(112,100,24));Box(Cargo,FVector(X,Y,69),FVector(90,85,90));
  for(int Side:{-1,1}) Box(Yellow,FVector(X+Side*32,Y,116),FVector(9,88,3));
 }
 // Floodlight masts, communications antenna, conduits and warning panels.
 for(FVector P:{FVector(-2750,-1050,0),FVector(-2750,1050,0),FVector(1550,-1150,0),FVector(1550,1150,0),FVector(2900,-750,0),FVector(2900,750,0)})
 {
  Box(Concrete,P+FVector(0,0,24),FVector(80,80,48));Box(Steel,P+FVector(0,0,280),FVector(18,18,520));
  Box(Steel,P+FVector(0,0,550),FVector(180,35,22));
  for(int Side:{-1,1}) { Box(Steel,P+FVector(Side*62,0,526),FVector(66,48,36));Box(Cyan,P+FVector(Side*62,-25,525),FVector(55,3,22)); }
  Box(Yellow,P+FVector(0,-11,110),FVector(22,3,65));
 }
 const FVector Antenna(-2950,1550,0);
 Box(Concrete,Antenna+FVector(0,0,25),FVector(180,180,50));
 Box(Steel,Antenna+FVector(0,0,430),FVector(25,25,820));
 for(int I=0;I<4;++I) Box(Steel,Antenna+FVector(0,0,420+I*100),FVector(240-I*45,15,12));
 Box(Amber,Antenna+FVector(0,0,850),FVector(20,20,20));
 // Reinforced perimeter piers and low angled braces preserve the existing entrances.
 for(int Side:{-1,1}) for(int Row=-2;Row<=2;++Row)
 {
  for(int End:{-1,1})
  {
   FVector P(Row*850+End*250,Side*2100,0);P.Z=ASCPOVTerrain::HeightAt(P.X,P.Y);
   Box(Concrete,P+FVector(0,0,105),FVector(65,190,210));
   Box(Steel,P+FVector(0,0,218),FVector(70,200,18));
   Box(Amber,P+FVector(0,-Side*100,180),FVector(30,4,12));
  }
 }
 auto Label=[&](FString Text,FVector P,float Yaw)
 {
  auto* C=NewObject<UTextRenderComponent>(Site);C->SetupAttachment(Root);C->SetText(FText::FromString(Text));C->SetWorldSize(38);C->SetTextRenderColor(FColor(185,205,214));C->SetHorizontalAlignment(EHTA_Center);C->SetRelativeLocation(P);C->SetRelativeRotation(FRotator(0,Yaw,0));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();
 };
 Label(TEXT("LOGISTICS  /  04"),FVector(2400,1295,100),-90);
 Label(TEXT("REPAIR BAY"),FVector(-600,1155,35),-90);
 // Landing-zone identifier is visible from both camera modes.
 Box(White,FVector(2200-90,0,18),FVector(25,330,2));Box(White,FVector(2200+90,0,18),FVector(25,330,2));Box(White,FVector(2200,0,18),FVector(180,25,2));
 UE_LOG(LogTemp,Display,TEXT("SCPOV_OUTPOST_DETAILS_READY"));
}
