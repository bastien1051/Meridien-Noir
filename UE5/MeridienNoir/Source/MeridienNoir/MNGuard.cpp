#include "MNGuard.h"
#include "MNMannequin.h"
#include "MNGuardAIController.h"
#include "MNCharacter.h"
#include "MNGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AMNGuard::AMNGuard()
{
	PrimaryActorTick.bCanEverTick = false;
	AIControllerClass = AMNGuardAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->MaxWalkSpeed = 170.f;
		Move->RotationRate = FRotator(0.f, 280.f, 0.f);
		Move->NavAgentProps.bCanCrouch = false;
	}
}

void AMNGuard::BeginPlay()
{
	Super::BeginPlay();
	ApplyLook();
}

void AMNGuard::ApplyLook()
{
	FLinearColor Color(0.16f, 0.22f, 0.48f);
	const TCHAR* Who = TEXT("garde");
	EMNCostume Costume = EMNCostume::Guard;
	if (bCivilian)
	{
		Color = FLinearColor(0.75f, 0.38f, 0.06f);
		Who = TEXT("docker");
		Costume = EMNCostume::Guard;
	}
	else if (bEnforcer)
	{
		Color = FLinearColor(0.12f, 0.04f, 0.05f);
		Who = TEXT("controleur");
	}
	MNMannequin::Dress(GetMesh(), Color, Who, Costume);
}

FString AMNGuard::StateLabel() const
{
	switch (State)
	{
	case EMNGuardState::Calme: return TEXT("CALME");
	case EMNGuardState::Mefiant: return TEXT("MÉFIANT");
	case EMNGuardState::Enquete: return TEXT("ENQUÊTE");
	case EMNGuardState::Alerte: return TEXT("ALERTE");
	case EMNGuardState::Fouille: return TEXT("FOUILLE");
	default: return TEXT("");
	}
}

void AMNGuard::SetState(EMNGuardState NewState)
{
	if (State == NewState || bDown || bTrainingDummy)
	{
		return;
	}
	const EMNGuardState Prev = State;
	State = NewState;
	AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this));
	if (NewState == EMNGuardState::Alerte && !bCountedAlert)
	{
		bCountedAlert = true;
		if (Mode)
		{
			Mode->AddDetection();
			Mode->Say(Callsign, bCivilian
				? TEXT("Hé ! Il y a quelqu'un qui ne devrait pas être là !")
				: FString::Printf(TEXT("Ici %s. Contact sur le quai, je demande un renfort."), *Callsign));
		}
	}
	else if (NewState == EMNGuardState::Mefiant && Prev == EMNGuardState::Calme && Mode)
	{
		Mode->Say(Callsign, TEXT("Vous avez entendu ?"));
	}
	else if (NewState == EMNGuardState::Enquete && Mode)
	{
		Mode->Say(Callsign, TEXT("Je vérifie le passage."));
	}
	else if (NewState == EMNGuardState::Fouille && Mode)
	{
		Mode->Say(Callsign, TEXT("Je ratisse le secteur."));
	}
	else if (NewState == EMNGuardState::Calme)
	{
		bCountedAlert = false;
		Detect = 0.f;
	}
}

void AMNGuard::HearNoise(const FVector& Origin, float Loudness)
{
	if (bDown || bGrabbed || bTrainingDummy)
	{
		return;
	}
	LastKnown = Origin;
	if (Loudness > 0.75f && FVector::Dist(Origin, GetActorLocation()) < 450.f)
	{
		SetState(EMNGuardState::Alerte);
	}
	else if (State != EMNGuardState::Alerte)
	{
		SetState(Loudness > 0.45f ? EMNGuardState::Enquete : EMNGuardState::Mefiant);
	}
}

void AMNGuard::SilenceDown(bool bLethal)
{
	if (bDown)
	{
		return;
	}
	bDown = true;
	bDead = bLethal;
	bGrabbed = false;
	State = EMNGuardState::Calme;
	if (AController* C = GetController())
	{
		C->UnPossess();
	}
}

void AMNGuard::Neutralize(bool bLethal)
{
	if (bDown)
	{
		return;
	}
	bDown = true;
	bDead = bLethal;
	bGrabbed = false;
	State = EMNGuardState::Calme;
	Detect = 0.f;
	if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (bLethal)
		{
			Mode->AddKill();
		}
		else
		{
			Mode->AddKnockout();
		}
	}
	if (AController* C = GetController())
	{
		C->UnPossess();
	}
	GetCapsuleComponent()->SetCapsuleHalfHeight(40.f);
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(false);
		const UMNMannequinAnimInstance* Anim = Cast<UMNMannequinAnimInstance>(MeshComp->GetAnimInstance());
		if (!Anim || !Anim->HasDeath())
		{
			MeshComp->SetRelativeRotation(FRotator(0.f, -90.f, 80.f));
			MeshComp->SetRelativeLocation(FVector(0.f, 30.f, -40.f));
		}
	}
}

void AMNGuard::MarkSpotted()
{
	if (bSpotted || bHiddenBody || !bDown)
	{
		return;
	}
	bSpotted = true;
	if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Mode->AddBodyFound();
		Mode->Say(Callsign, TEXT("Homme à terre !"));
	}
}

void AMNGuard::ApplyMelee(AMNCharacter* From)
{
	if (bDown)
	{
		return;
	}
	if (Stun > 0.f)
	{
		Neutralize(false);
		return;
	}
	++MeleeHits;
	Stun = 0.45f;
	if (From)
	{
		LastKnown = From->GetActorLocation();
	}
	if (!bCivilian)
	{
		SetState(EMNGuardState::Alerte);
	}
	if (MeleeHits >= 3 && !bTrainingDummy)
	{
		Neutralize(false);
	}
}

float AMNGuard::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDown)
	{
		return 0.f;
	}
	Health -= DamageAmount;
	if (DamageCauser)
	{
		LastKnown = DamageCauser->GetActorLocation();
	}
	SetState(EMNGuardState::Alerte);
	if (Health <= 0.f)
	{
		Neutralize(true);
	}
	return DamageAmount;
}
