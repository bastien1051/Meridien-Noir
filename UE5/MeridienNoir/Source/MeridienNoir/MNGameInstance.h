#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MNTypes.h"
#include "MNGameInstance.generated.h"

UCLASS()
class MERIDIENNOIR_API UMNGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	EMNDifficulty Difficulty = EMNDifficulty::Agent;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	EMNQuality Quality = EMNQuality::Moyenne;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	float Brightness = 1.15f;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	float MouseSensitivity = 0.12f;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	float StickSensitivity = 70.f;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	bool bInvertY = false;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	float Volume = 0.85f;

	UPROPERTY(BlueprintReadWrite, Category = "Reglages")
	bool bUsingGamepad = false;

	UPROPERTY(BlueprintReadWrite, Category = "Mission")
	bool bKnowsDoorCode = false;

	void ApplyQuality(EMNQuality InQuality);
	void ApplyBrightness(float InBrightness);
	void ApplyVolume(float InVolume);

	float SightRange() const;
	float DetectRate() const;
	int32 StartingReserve() const;
	bool ShowHints() const;

	static const TCHAR* DoorCode();
};
