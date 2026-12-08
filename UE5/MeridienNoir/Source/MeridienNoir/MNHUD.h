#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MNHUD.generated.h"

UCLASS()
class MERIDIENNOIR_API AMNHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
