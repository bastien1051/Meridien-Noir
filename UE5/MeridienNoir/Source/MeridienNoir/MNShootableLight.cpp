#include "MNShootableLight.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AMNShootableLight::AMNShootableLight()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Pole = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pole"));
	Pole->SetMobility(EComponentMobility::Movable);
	Pole->SetupAttachment(RootComponent);
	Pole->SetRelativeScale3D(FVector(0.12f, 0.12f, 4.6f));
	Pole->SetRelativeLocation(FVector(0.f, 0.f, 230.f));
	Pole->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Pole->SetCollisionResponseToAllChannels(ECR_Ignore);
	Pole->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	Bulb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bulb"));
	Bulb->SetMobility(EComponentMobility::Movable);
	Bulb->SetupAttachment(RootComponent);
	Bulb->SetRelativeScale3D(FVector(0.28f));
	Bulb->SetRelativeLocation(FVector(0.f, 0.f, 460.f));
	Bulb->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Bulb->SetCollisionResponseToAllChannels(ECR_Ignore);
	Bulb->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Cube.Succeeded())
	{
		Pole->SetStaticMesh(Cube.Object);
	}
	if (Sphere.Succeeded())
	{
		Bulb->SetStaticMesh(Sphere.Object);
	}

	Spot = CreateDefaultSubobject<USpotLightComponent>(TEXT("Spot"));
	Spot->SetMobility(EComponentMobility::Movable);
	Spot->SetupAttachment(Bulb);
	Spot->SetRelativeRotation(FRotator(-80.f, 0.f, 0.f));
	Spot->SetIntensity(28000.f);
	Spot->SetAttenuationRadius(Range);
	Spot->SetInnerConeAngle(18.f);
	Spot->SetOuterConeAngle(42.f);
	Spot->SetLightColor(FLinearColor(1.f, 0.58f, 0.22f));
	Spot->SetCastShadows(false);
	Spot->SetUseInverseSquaredFalloff(true);

	Fill = CreateDefaultSubobject<UPointLightComponent>(TEXT("Fill"));
	Fill->SetMobility(EComponentMobility::Movable);
	Fill->SetupAttachment(Bulb);
	Fill->SetIntensity(3500.f);
	Fill->SetAttenuationRadius(700.f);
	Fill->SetLightColor(FLinearColor(1.f, 0.64f, 0.3f));
	Fill->SetCastShadows(false);
}

void AMNShootableLight::SetLit(bool bOn)
{
	bLit = bOn;
	if (Spot)
	{
		Spot->SetVisibility(bOn);
		Spot->SetCastShadows(bOn && bCastShadow);
	}
	if (Fill)
	{
		Fill->SetVisibility(bOn);
	}
}

void AMNShootableLight::ShootOut()
{
	if (!bLit)
	{
		return;
	}
	SetLit(false);
}

FVector AMNShootableLight::GetBulbLocation() const
{
	return Bulb ? Bulb->GetComponentLocation() : GetActorLocation() + FVector(0, 0, 460);
}

void AMNShootableLight::GetAll(const UWorld* World, TArray<AMNShootableLight*>& Out)
{
	Out.Reset();
	if (!World)
	{
		return;
	}
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(World, AMNShootableLight::StaticClass(), Found);
	for (AActor* A : Found)
	{
		if (AMNShootableLight* L = Cast<AMNShootableLight>(A))
		{
			Out.Add(L);
		}
	}
}
