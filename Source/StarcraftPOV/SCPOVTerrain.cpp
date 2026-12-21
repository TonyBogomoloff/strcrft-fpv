#include "SCPOVTerrain.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

ASCPOVTerrain::ASCPOVTerrain()
{
 PrimaryActorTick.bCanEverTick=false;
 Terrain=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Terrain"));
 SetRootComponent(Terrain);
 Terrain->bUseAsyncCooking=false;
 Terrain->SetCollisionObjectType(ECC_WorldStatic);
 Terrain->bUseComplexAsSimpleCollision=true;
 Terrain->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 Terrain->SetCollisionResponseToAllChannels(ECR_Block);
}
float ASCPOVTerrain::HeightAt(float X,float Y)
{
 const float Radius=FMath::Sqrt(X*X+Y*Y);
 const float T=FMath::Clamp((Radius-4000.f)/2300.f,0.f,1.f);
 const float Blend=T*T*(3.f-2.f*T);
 const float Broad=FMath::PerlinNoise2D(FVector2D(X,Y)*.00031f+FVector2D(13.7f,29.3f));
 const float Ridge=1.f-FMath::Abs(FMath::PerlinNoise2D(FVector2D(X,Y)*.00072f+FVector2D(7.1f,81.4f)));
 const float Detail=FMath::PerlinNoise2D(FVector2D(X,Y)*.0024f);
 const float Local=FMath::Clamp(150.f+(Broad*.5f+.5f)*390.f+Ridge*290.f+Detail*70.f,150.f,900.f);
 const float FarRise=FMath::Clamp((Radius-10000.f)/16000.f,0.f,1.f);
 const float Rolling=20.f+35.f*(FMath::Sin(X/370.f)*FMath::Cos(Y/490.f)+1.f)*.5f+60.f*(FMath::PerlinNoise2D(FVector2D(X,Y)*.0009f+FVector2D(51.2f,9.3f))*.5f+.5f);
 float Height=FMath::Lerp(Rolling,Local+FarRise*(450.f+400.f*Ridge),Blend);
 auto Flatten=[&](float CX,float CY,float HalfX,float HalfY,float Transition)
 {
  const float DX=FMath::Max(0.f,FMath::Abs(X-CX)-HalfX);
  const float DY=FMath::Max(0.f,FMath::Abs(Y-CY)-HalfY);
  const float Distance=FMath::Sqrt(DX*DX+DY*DY);
  const float Alpha=FMath::Clamp(Distance/Transition,0.f,1.f);
  Height*=Alpha*Alpha*(3.f-2.f*Alpha);
 };
 Flatten(0,0,3100,1900,400); // Graded industrial base, with a soft transition to natural terrain.
 Flatten(-900,0,600,550,220); // Walk-in bunker foundation only.
 Flatten(-1800,-1300,450,300,200);
 Flatten(-1800,1300,450,300,200);
 Flatten(2200,0,550,650,250); // Evacuation landing pad.
 Flatten(-100,-620,100,100,170);
 Flatten(-100,620,100,100,170);
 Flatten(0,0,120,120,180); // Small initial deployment spot.
 return Height;
}
void ASCPOVTerrain::BeginPlay()
{
 Super::BeginPlay();
 BuildTerrain();
}
void ASCPOVTerrain::BuildTerrain()
{
 constexpr int32 Size=121;
 constexpr float Extent=10000.f;
 constexpr float Step=2.f*Extent/(Size-1);
 TArray<FVector> Vertices,Normals;
 TArray<int32> Triangles;
 TArray<FVector2D> UV;
 TArray<FLinearColor> Colors;
 TArray<FProcMeshTangent> Tangents;
 Vertices.Reserve(Size*Size); Normals.Reserve(Size*Size); UV.Reserve(Size*Size); Tangents.Reserve(Size*Size); Colors.Reserve(Size*Size);
 auto AddVertex=[&](float X,float Y)
 {
  const float Dx=(HeightAt(X+60,Y)-HeightAt(X-60,Y))/120.f;
  const float Dy=(HeightAt(X,Y+60)-HeightAt(X,Y-60))/120.f;
  Vertices.Add(FVector(X,Y,HeightAt(X,Y)));
  Normals.Add(FVector(-Dx,-Dy,1).GetSafeNormal());
  Tangents.Add(FProcMeshTangent(FVector(1,0,Dx).GetSafeNormal(),false));
  UV.Add(FVector2D(X/600.f,Y/600.f));
  const float SlopeRock=FMath::Clamp((.97f-static_cast<float>(Normals.Last().Z))*6.f,0.f,1.f);
  // Broad exposed-rock patches break up the repeating dirt even on gentle ground.
  // Two world-space noise scales soften their edges without changing the surface.
  const FVector2D WorldXY(X,Y);
  const float BroadPatch=FMath::PerlinNoise2D(WorldXY*.00065f+FVector2D(38.1f,72.7f));
  const float PatchEdge=FMath::PerlinNoise2D(WorldXY*.0017f+FVector2D(9.4f,56.2f));
  const float PatchNoise=.5f+.5f*(BroadPatch*.75f+PatchEdge*.25f);
  const float PatchAlpha=FMath::Clamp((PatchNoise-.42f)/.24f,0.f,1.f);
  const float PatchRock=.62f*PatchAlpha*PatchAlpha*(3.f-2.f*PatchAlpha);
  const float RockBlend=1.f-(1.f-SlopeRock)*(1.f-PatchRock);
  Colors.Add(FLinearColor(RockBlend,1.f,1.f,1.f));
 };
 for(int32 Y=0;Y<Size;++Y) for(int32 X=0;X<Size;++X) AddVertex(-Extent+X*Step,-Extent+Y*Step);
 for(int32 Y=0;Y<Size-1;++Y) for(int32 X=0;X<Size-1;++X)
 {
  const int32 A=Y*Size+X,B=A+1,C=A+Size,D=C+1;
  Triangles.Append({A,C,B,B,C,D});
 }
 Terrain->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UV,Colors,Tangents,true);
 UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Terrain.M_Terrain"));
 if(!Ground)
 {
  if(UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Prototype.M_Prototype")))
  {
   UMaterialInstanceDynamic* Fallback=UMaterialInstanceDynamic::Create(Base,this);
   Fallback->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.2f,.13f,.075f));
   Ground=Fallback;
  }
 }
 if(Ground) Terrain->SetMaterial(0,Ground);
 // Low-poly outer ridges extend beyond the main grid to hide its square edge.
 Vertices.Reset(); Normals.Reset(); Triangles.Reset(); UV.Reset(); Colors.Reset(); Tangents.Reset();
 constexpr int32 Segments=256;
 const float Radii[]={9500.f,12000.f,17000.f,24000.f,35000.f};
 for(float Radius:Radii)
  for(int32 I=0;I<=Segments;++I)
  {
   const float Angle=I*2.f*PI/Segments;
   AddVertex(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius);
  }
 for(int32 Ring=0;Ring<4;++Ring) for(int32 I=0;I<Segments;++I)
 {
  const int32 A=Ring*(Segments+1)+I,B=A+1,C=A+Segments+1,D=C+1;
  Triangles.Append({A,B,C,B,D,C});
 }
 Terrain->CreateMeshSection_LinearColor(1,Vertices,Triangles,Normals,UV,Colors,Tangents,false);
 UMaterialInterface* Rock=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Rock.M_Rock"));
 if(Rock || Ground) Terrain->SetMaterial(1,Rock?Rock:Ground);
 UE_LOG(LogTemp,Display,TEXT("SCPOV_TERRAIN_READY grid=121 triangles=28800 async_collision=0"));
}
