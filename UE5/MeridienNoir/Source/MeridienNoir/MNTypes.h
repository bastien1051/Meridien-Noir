#pragma once

#include "CoreMinimal.h"
#include "MNTypes.generated.h"

UENUM(BlueprintType)
enum class EMNDifficulty : uint8
{
	Recrue,
	Agent,
	Veteran,
	Fantome
};

UENUM(BlueprintType)
enum class EMNQuality : uint8
{
	Basse,
	Moyenne,
	Elevee,
	Ultra
};

UENUM(BlueprintType)
enum class EMNGuardState : uint8
{
	Calme,
	Mefiant,
	Enquete,
	Alerte,
	Fouille
};

UENUM(BlueprintType)
enum class EMNInteractKind : uint8
{
	Manifest,
	Tracker,
	Hostage,
	Door,
	Exfil,
	HideSpot,
	Outfit,
	TrainingMark
};

UENUM(BlueprintType)
enum class EMNLevelId : uint8
{
	None,
	Marseille,
	Training
};
