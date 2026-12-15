#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SCPOVHUD.generated.h"
UCLASS()
class STARCRAFTPOV_API ASCPOVHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
