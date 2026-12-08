#include "MNInteractPoint.h"
#include "Components/SphereComponent.h"

AMNInteractPoint::AMNInteractPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	USphereComponent* Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(40.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(Sphere);
}
