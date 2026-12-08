#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "MNMannequin.generated.h"

class UBlendSpace;
class UCameraComponent;
class USkeletalMeshComponent;

enum class EMNCostume : uint8
{
	Plain,
	Hero,
	Guard,
	Hostage
};

UCLASS()
class MERIDIENNOIR_API UMNMannequinAnimInstance : public UAnimSingleNodeInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	void LoadClips();
	bool HasDeath() const { return Death != nullptr; }

	UPROPERTY()
	FLinearColor BodyTint = FLinearColor(0.1f, 0.12f, 0.16f);

	EMNCostume Costume = EMNCostume::Plain;

	int32 TintFrames = 0;

private:
	UPROPERTY()
	TObjectPtr<UAnimationAsset> Idle;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Walk;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Run;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> CrouchWalk;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Death;

	UPROPERTY()
	TObjectPtr<UBlendSpace> WalkRun;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Current;

	bool bDeathHeld = false;
};

namespace MNMannequin
{
	void Dress(USkeletalMeshComponent* MeshComp, const FLinearColor& Tint, const TCHAR* Who, EMNCostume Costume = EMNCostume::Plain);
	void ApplyTint(USkeletalMeshComponent* MeshComp, const FLinearColor& Tint);
	void ApplyVision(UCameraComponent* Camera, bool bNightVision, bool bThermal, float UserBrightness);
	bool HasBody(const USkeletalMeshComponent* MeshComp);
}
