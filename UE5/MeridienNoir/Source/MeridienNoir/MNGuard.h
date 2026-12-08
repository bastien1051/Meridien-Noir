#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MNTypes.h"
#include "MNGuard.generated.h"

UCLASS()
class MERIDIENNOIR_API AMNGuard : public ACharacter
{
	GENERATED_BODY()

public:
	AMNGuard();

	virtual void BeginPlay() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(EditAnywhere, Category = "Garde")
	FName GuardId = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Garde")
	FString Callsign = TEXT("Sentinelle");

	UPROPERTY(EditAnywhere, Category = "Garde")
	bool bEnforcer = false;

	UPROPERTY(EditAnywhere, Category = "Garde")
	bool bCivilian = false;

	UPROPERTY(EditAnywhere, Category = "Garde")
	bool bKnowsCode = false;

	UPROPERTY(EditAnywhere, Category = "Garde")
	bool bTrainingDummy = false;

	UPROPERTY(EditAnywhere, Category = "Garde")
	TArray<FVector> Patrol;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	EMNGuardState State = EMNGuardState::Calme;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	float Detect = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	bool bDown = false;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	bool bDead = false;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	bool bHiddenBody = false;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	bool bGrabbed = false;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	float Stun = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	int32 MeleeHits = 0;

	UPROPERTY(VisibleAnywhere, Category = "Garde")
	FVector LastKnown = FVector::ZeroVector;

	void Neutralize(bool bLethal);
	void SilenceDown(bool bLethal);
	void HearNoise(const FVector& Origin, float Loudness);
	void SetState(EMNGuardState NewState);
	FString StateLabel() const;
	bool IsAlert() const { return State == EMNGuardState::Alerte && !bDown; }

protected:
	void TryLoadMesh();
	float Health = 40.f;
	bool bCountedAlert = false;
	bool bSpotted = false;

public:
	void MarkSpotted();
	void ApplyMelee(class AMNCharacter* From);
};
