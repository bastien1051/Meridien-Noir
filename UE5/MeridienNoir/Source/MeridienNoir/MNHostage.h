#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MNHostage.generated.h"

UCLASS()
class MERIDIENNOIR_API AMNHostage : public ACharacter
{
	GENERATED_BODY()

public:
	AMNHostage();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, Category = "Otage")
	bool bFreed = false;

	UFUNCTION(BlueprintCallable, Category = "Otage")
	void FreeHostage();

protected:
	void TryLoadMesh();
};
