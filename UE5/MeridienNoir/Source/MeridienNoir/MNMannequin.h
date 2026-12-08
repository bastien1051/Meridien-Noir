#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "MNMannequin.generated.h"

class UBlendSpace;
class UCameraComponent;
class USkeletalMeshComponent;

UCLASS()
class MERIDIENNOIR_API UMNMannequinAnimInstance : public UAnimSingleNodeInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	void LoadClips();

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Idle;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Walk;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Run;

	UPROPERTY()
	TObjectPtr<UBlendSpace> WalkRun;

	UPROPERTY()
	TObjectPtr<UAnimationAsset> Current;
};

enum class EMNCostume : uint8
{
	Plain,
	Hero,
	Guard,
	Hostage
};

namespace MNMannequin
{
	void Dress(USkeletalMeshComponent* MeshComp, const FLinearColor& Tint, const TCHAR* Who, EMNCostume Costume = EMNCostume::Plain);
	void ApplyTint(USkeletalMeshComponent* MeshComp, const FLinearColor& Tint);
	void ApplyVision(UCameraComponent* Camera, bool bNightVision, bool bThermal, float UserBrightness);
	bool HasBody(const USkeletalMeshComponent* MeshComp);
}
