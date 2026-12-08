#include "MNHostage.h"
#include "MNCharacter.h"
#include "MNGameMode.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AMNHostage::AMNHostage()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->MaxWalkSpeed = 240.f;
		Move->RotationRate = FRotator(0.f, 360.f, 0.f);
	}
}

void AMNHostage::BeginPlay()
{
	Super::BeginPlay();
	TryLoadMesh();
}

void AMNHostage::TryLoadMesh()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}
	MeshComp->SetRelativeLocation(FVector(0.f, 0.f, -88.f));
	MeshComp->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	if (USkeletalMesh* Body = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")))
	{
		MeshComp->SetSkeletalMesh(Body);
	}
	else if (USkeletalMesh* Alt = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny")))
	{
		MeshComp->SetSkeletalMesh(Alt);
	}
	if (UClass* ABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny.ABP_Manny_C")))
	{
		MeshComp->SetAnimInstanceClass(ABP);
	}
}

void AMNHostage::FreeHostage()
{
	if (bFreed)
	{
		return;
	}
	bFreed = true;
	if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Mode->Say(TEXT("MATHIS"), TEXT("Morel. Cellule Argus. On part."));
		Mode->Say(TEXT("MOREL"), TEXT("Ils voulaient ma signature sans lecture. Halvard paie le silence."));
		Mode->CompleteObjective(TEXT("hostage"));
	}
}

void AMNHostage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bFreed)
	{
		return;
	}
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}
	const FVector To = Player->GetActorLocation() - GetActorLocation();
	const float Dist = To.Size2D();
	if (Dist > 1800.f)
	{
		SetActorLocation(Player->GetActorLocation() - Player->GetActorForwardVector() * 160.f + FVector(0, 0, 20.f), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	if (Dist > 220.f && GetCharacterMovement())
	{
		GetCharacterMovement()->AddInputVector(To.GetSafeNormal2D());
	}
}
