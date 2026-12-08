#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MNTypes.h"
#include "MNSaveGame.generated.h"

UCLASS()
class MERIDIENNOIR_API UMNSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	EMNLevelId Level = EMNLevelId::Marseille;

	UPROPERTY()
	EMNDifficulty Difficulty = EMNDifficulty::Agent;

	UPROPERTY()
	FVector PlayerLocation = FVector::ZeroVector;

	UPROPERTY()
	FRotator PlayerRotation = FRotator::ZeroRotator;

	UPROPERTY()
	float Health = 100.f;

	UPROPERTY()
	int32 Mag = 12;

	UPROPERTY()
	int32 Reserve = 24;

	UPROPERTY()
	bool bDisguised = false;

	UPROPERTY()
	bool bHostageFreed = false;

	UPROPERTY()
	bool bDoorOpen = false;

	UPROPERTY()
	bool bKnowsCode = false;

	UPROPERTY()
	TArray<FName> DoneObjectives;

	UPROPERTY()
	TArray<FName> LightsOff;

	UPROPERTY()
	TArray<FName> GuardsDown;

	UPROPERTY()
	TArray<FName> GuardsDead;

	UPROPERTY()
	int32 Detections = 0;

	UPROPERTY()
	int32 Kills = 0;

	UPROPERTY()
	int32 Knockouts = 0;

	UPROPERTY()
	int32 BodiesFound = 0;

	UPROPERTY()
	float Elapsed = 0.f;

	UPROPERTY()
	int32 TrainingStep = 0;
};
