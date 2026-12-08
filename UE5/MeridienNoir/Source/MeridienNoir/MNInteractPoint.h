#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MNTypes.h"
#include "MNInteractPoint.generated.h"

UCLASS()
class MERIDIENNOIR_API AMNInteractPoint : public AActor
{
	GENERATED_BODY()

public:
	AMNInteractPoint();

	UPROPERTY(EditAnywhere, Category = "Interaction")
	EMNInteractKind Kind = EMNInteractKind::Manifest;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	FName PointId = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	FText Prompt;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	bool bEnabled = true;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetPromptText(const FText& InPrompt) { Prompt = InPrompt; }
};
