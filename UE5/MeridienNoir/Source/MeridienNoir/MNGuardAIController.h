#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MNGuardAIController.generated.h"

class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;
class AMNGuard;
class AMNCharacter;

UCLASS()
class MERIDIENNOIR_API AMNGuardAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMNGuardAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void OnPerceived(AActor* Actor, FAIStimulus Stimulus);

protected:
	UPROPERTY()
	TObjectPtr<UAIPerceptionComponent> OwnedPerception;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	void RunState(float DeltaSeconds, AMNGuard* Guard, AMNCharacter* Player);
	void Steer(AMNGuard* Guard, const FVector& Target, float Speed);
	bool HasLine(const FVector& From, const FVector& To) const;

	int32 PatrolIndex = 0;
	float SearchTime = 0.f;
	float LostTime = 0.f;
	float AttackCooldown = 0.f;
	bool bSawPlayer = false;
	bool bBound = false;
};
