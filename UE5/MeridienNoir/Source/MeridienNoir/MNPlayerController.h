#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MNPlayerController.generated.h"

class SWidget;

UCLASS()
class MERIDIENNOIR_API AMNPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMNPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

	void ShowMainMenu();
	void ShowOptions();
	void ShowPause();
	void ShowRating(const FString& Rank, const FString& Line);
	void HideMenus();
	void StartMission(const FVector& InSpawnLocation);
	bool IsMenuOpen() const { return bMenuOpen; }

private:
	void CloseMenu();
	void TogglePause();
	TSharedPtr<SWidget> ActiveWidget;
	bool bMenuOpen = false;
	bool bMissionPawn = false;
};
