#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MNShootableLight.generated.h"

UCLASS()
class MERIDIENNOIR_API AMNShootableLight : public AActor
{
	GENERATED_BODY()

public:
	AMNShootableLight();

	UPROPERTY(EditAnywhere, Category = "Lumiere")
	FName LightId = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Lumiere")
	float Range = 3400.f;

	UPROPERTY(EditAnywhere, Category = "Lumiere")
	float Lux = 0.85f;

	UPROPERTY(EditAnywhere, Category = "Lumiere")
	bool bCastShadow = false;

	UPROPERTY(VisibleAnywhere, Category = "Lumiere")
	bool bLit = true;

	UFUNCTION(BlueprintCallable, Category = "Lumiere")
	void SetLit(bool bOn);
	void UseStreetLampMesh(class UStaticMesh* LampMesh);

	UFUNCTION(BlueprintCallable, Category = "Lumiere")
	void ShootOut();

	FVector GetBulbLocation() const;

	static void GetAll(const UWorld* World, TArray<AMNShootableLight*>& Out);

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UStaticMeshComponent> Pole;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UStaticMeshComponent> Bulb;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class USpotLightComponent> Spot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UPointLightComponent> Fill;
};
