#include "MNGuardAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MNCharacter.h"
#include "MNGameInstance.h"
#include "MNGameMode.h"
#include "MNGuard.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"

AMNGuardAIController::AMNGuardAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	OwnedPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SetPerceptionComponent(*OwnedPerception);
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));

	SightConfig->SightRadius = 1800.f;
	SightConfig->LoseSightRadius = 2200.f;
	SightConfig->PeripheralVisionAngleDegrees = 55.f;
	SightConfig->SetMaxAge(1.5f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	HearingConfig->HearingRange = 1400.f;
	HearingConfig->SetMaxAge(2.f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	OwnedPerception->ConfigureSense(*SightConfig);
	OwnedPerception->ConfigureSense(*HearingConfig);
	OwnedPerception->SetDominantSense(UAISense_Sight::StaticClass());
}

void AMNGuardAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (UMNGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<UMNGameInstance>() : nullptr)
	{
		if (SightConfig)
		{
			SightConfig->SightRadius = GI->SightRange();
			SightConfig->LoseSightRadius = GI->SightRange() + 400.f;
			OwnedPerception->ConfigureSense(*SightConfig);
		}
	}
	if (!bBound && OwnedPerception)
	{
		OwnedPerception->OnTargetPerceptionUpdated.AddDynamic(this, &AMNGuardAIController::OnPerceived);
		bBound = true;
	}
}

void AMNGuardAIController::OnPerceived(AActor* Actor, FAIStimulus Stimulus)
{
	AMNGuard* Guard = Cast<AMNGuard>(GetPawn());
	AMNCharacter* Player = Cast<AMNCharacter>(Actor);
	if (!Guard || Guard->bDown || Guard->bTrainingDummy)
	{
		return;
	}
	if (Player && Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{
		bSawPlayer = Stimulus.WasSuccessfullySensed();
		if (bSawPlayer)
		{
			Guard->LastKnown = Player->GetActorLocation();
			LostTime = 0.f;
		}
	}
	else if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>() && Stimulus.WasSuccessfullySensed())
	{
		Guard->HearNoise(Stimulus.StimulusLocation, Stimulus.Strength);
	}
	else if (AMNGuard* Other = Cast<AMNGuard>(Actor))
	{
		if (Other->bDown && !Other->bHiddenBody && Stimulus.WasSuccessfullySensed())
		{
			Other->MarkSpotted();
			Guard->LastKnown = Other->GetActorLocation();
			Guard->SetState(Other->bDead ? EMNGuardState::Alerte : EMNGuardState::Enquete);
		}
	}
}

void AMNGuardAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AMNGuard* Guard = Cast<AMNGuard>(GetPawn());
	if (!Guard || Guard->bDown || Guard->bGrabbed)
	{
		return;
	}
	if (Guard->Stun > 0.f)
	{
		Guard->Stun -= DeltaSeconds;
		return;
	}
	AMNCharacter* Player = nullptr;
	if (UWorld* World = GetWorld())
	{
		Player = Cast<AMNCharacter>(UGameplayStatics::GetPlayerPawn(World, 0));
	}
	if (Player && bSawPlayer && Player->bAlive)
	{
		const float Dist = FVector::Dist(Guard->GetActorLocation(), Player->GetActorLocation());
		const float Exposure = Player->GetExposure();
		const bool bOutOfSight = Exposure < 0.12f && Dist > 450.f && !Player->bSprinting;
		if (!bOutOfSight)
		{
			if (Player->bDisguised && !Guard->bEnforcer)
			{
				Player->NoteDisguiseWatch(DeltaSeconds, Dist, Player->bSprinting);
				if (Player->Suspicion >= 1.f)
				{
					Guard->LastKnown = Player->GetActorLocation();
					Guard->SetState(EMNGuardState::Alerte);
				}
				else if (Player->Suspicion > 0.45f)
				{
					Guard->SetState(EMNGuardState::Mefiant);
				}
			}
			else
			{
				float Rate = 0.35f;
				if (UMNGameInstance* GI = GetWorld()->GetGameInstance<UMNGameInstance>())
				{
					Rate = GI->DetectRate();
				}
				Rate *= (0.25f + Exposure);
				if (Player->bIsCrouched) Rate *= 0.55f;
				if (Player->bInCover) Rate *= 0.5f;
				if (Player->bSprinting) Rate *= 1.35f;
				Guard->Detect = FMath::Clamp(Guard->Detect + Rate * DeltaSeconds, 0.f, 1.f);
				if (Guard->Detect >= 1.f)
				{
					Guard->SetState(EMNGuardState::Alerte);
				}
				else if (Guard->Detect > 0.28f && Guard->State == EMNGuardState::Calme)
				{
					Guard->SetState(EMNGuardState::Mefiant);
				}
			}
		}
	}
	else
	{
		LostTime += DeltaSeconds;
		if (Guard->State != EMNGuardState::Alerte)
		{
			Guard->Detect = FMath::Max(0.f, Guard->Detect - DeltaSeconds * 0.15f);
		}
		if (Guard->State == EMNGuardState::Alerte && LostTime > 7.f)
		{
			Guard->SetState(EMNGuardState::Fouille);
		}
		if (Guard->State == EMNGuardState::Mefiant && Guard->Detect <= 0.05f && LostTime > 2.5f)
		{
			Guard->SetState(EMNGuardState::Calme);
		}
	}
	RunState(DeltaSeconds, Guard, Player);
}

void AMNGuardAIController::RunState(float DeltaSeconds, AMNGuard* Guard, AMNCharacter* Player)
{
	AttackCooldown = FMath::Max(0.f, AttackCooldown - DeltaSeconds);
	const FVector Home = Guard->Patrol.Num() > 0 ? Guard->Patrol[0] : Guard->GetActorLocation();
	switch (Guard->State)
	{
	case EMNGuardState::Calme:
		if (Guard->Patrol.Num() > 0)
		{
			const FVector Target = Guard->Patrol[PatrolIndex];
			if (FVector::Dist2D(Guard->GetActorLocation(), Target) < 80.f)
			{
				PatrolIndex = (PatrolIndex + 1) % Guard->Patrol.Num();
			}
			else
			{
				Steer(Guard, Target, Guard->bCivilian ? 120.f : 160.f);
			}
		}
		break;
	case EMNGuardState::Mefiant:
		SetFocalPoint(Guard->LastKnown);
		break;
	case EMNGuardState::Enquete:
		if (FVector::Dist2D(Guard->GetActorLocation(), Guard->LastKnown) > 120.f)
		{
			Steer(Guard, Guard->LastKnown, 230.f);
		}
		else
		{
			SearchTime += DeltaSeconds;
			if (SearchTime > 5.f)
			{
				Guard->SetState(EMNGuardState::Fouille);
			}
		}
		break;
	case EMNGuardState::Alerte:
		if (Player && Player->bAlive && LostTime < 1.2f)
		{
			const float Dist = FVector::Dist(Guard->GetActorLocation(), Player->GetActorLocation());
			if (Guard->bCivilian)
			{
				Steer(Guard, Guard->GetActorLocation() - (Player->GetActorLocation() - Guard->GetActorLocation()).GetSafeNormal2D() * 400.f, 320.f);
			}
			else if (Dist > 180.f)
			{
				Steer(Guard, Player->GetActorLocation(), 340.f);
			}
			else if (AttackCooldown <= 0.f)
			{
				AttackCooldown = 1.3f;
				Player->ApplyHurt(14.f, Guard);
			}
			if (!Guard->bCivilian && Dist < 1600.f && Dist > 200.f && AttackCooldown <= 0.05f && HasLine(Guard->GetActorLocation() + FVector(0, 0, 60), Player->GetActorLocation() + FVector(0, 0, 50)))
			{
				AttackCooldown = 1.4f;
				Player->ApplyHurt(12.f, Guard);
				UAISense_Hearing::ReportNoiseEvent(this, Guard->GetActorLocation(), 1.f, Guard, 1800.f);
			}
		}
		else
		{
			Steer(Guard, Guard->LastKnown, 240.f);
		}
		break;
	case EMNGuardState::Fouille:
		SearchTime += DeltaSeconds;
		if (SearchTime > 6.f)
		{
			Guard->SetState(EMNGuardState::Calme);
		}
		else
		{
			Steer(Guard, Guard->LastKnown + FVector(FMath::Sin(SearchTime) * 250.f, FMath::Cos(SearchTime) * 250.f, 0.f), 180.f);
		}
		break;
	default:
		break;
	}
	if (Guard->State == EMNGuardState::Calme && Guard->Patrol.Num() == 0)
	{
		SetFocalPoint(Home + Guard->GetActorForwardVector() * 200.f);
	}
}

void AMNGuardAIController::Steer(AMNGuard* Guard, const FVector& Target, float Speed)
{
	if (!Guard || !Guard->GetCharacterMovement())
	{
		return;
	}
	Guard->GetCharacterMovement()->MaxWalkSpeed = Speed;
	const FVector Dir = (Target - Guard->GetActorLocation()).GetSafeNormal2D();
	if (!Dir.IsNearlyZero())
	{
		Guard->AddMovementInput(Dir, 1.f);
	}
}

bool AMNGuardAIController::HasLine(const FVector& From, const FVector& To) const
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MNGuardShot), false, GetPawn());
	return !GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
}
