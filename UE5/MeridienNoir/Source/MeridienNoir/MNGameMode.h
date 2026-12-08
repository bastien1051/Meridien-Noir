#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MNTypes.h"
#include "MNGameMode.generated.h"

class AMNLevelDirector;
class AMNCharacter;
class UMNSaveGame;

UCLASS()
class MERIDIENNOIR_API AMNGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMNGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY()
	TObjectPtr<AMNLevelDirector> Director;

	UPROPERTY()
	FString SubtitleSpeaker;

	UPROPERTY()
	FString SubtitleLine;

	UPROPERTY()
	bool bMissionActive = false;

	UPROPERTY()
	bool bMissionEnded = false;

	UPROPERTY()
	float Elapsed = 0.f;

	UPROPERTY()
	int32 Detections = 0;

	UPROPERTY()
	int32 Kills = 0;

	UPROPERTY()
	int32 Knockouts = 0;

	UPROPERTY()
	int32 BodiesFound = 0;

	UPROPERTY()
	TArray<FName> Done;

	UPROPERTY()
	FString RankName;

	UPROPERTY()
	FString RankLine;

	void Say(const FString& Speaker, const FString& Line, float Seconds = 3.6f);
	bool IsDone(FName Id) const;
	void CompleteObjective(FName Id);
	void AddDetection();
	void AddKill();
	void AddKnockout();
	void AddBodyFound();
	FString ComputeRank() const;
	void FinishMission();

	void StartMarseille();
	void StartTraining();
	void ReturnToTitle();
	void WriteCheckpoint();
	bool LoadCheckpoint();

	UFUNCTION(BlueprintCallable, Category = "Photos")
	void BeginShots();

	UFUNCTION()
	void PollShotWarmup();

	UFUNCTION()
	void StageShot();

	UFUNCTION()
	void CaptureShot();

	bool bShotsPending = false;
	bool bShotWarmup = false;
	bool bShadersFlushed = false;
	int32 ShotIndex = -1;
	float ShotWait = 0.f;
	FTimerHandle ShotTimerHandle;

private:
	float SubtitleLeft = 0.f;
	void EnsureDirector(EMNLevelId Level);
	void EnsureShotHero();
	UMNSaveGame* MakeSave() const;
	void ApplySave(UMNSaveGame* Save);
};
