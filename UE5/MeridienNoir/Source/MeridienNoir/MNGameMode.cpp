#include "MNGameMode.h"
#include "MeridienNoir.h"
#include "MNMannequin.h"
#include "MNCharacter.h"
#include "MNGameInstance.h"
#include "MNHostage.h"
#include "MNLevelDirector.h"
#include "MNPlayerController.h"
#include "MNHUD.h"
#include "MNSaveGame.h"
#include "Camera/CameraActor.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"

AMNGameMode::AMNGameMode()
{
	PlayerControllerClass = AMNPlayerController::StaticClass();
	HUDClass = AMNHUD::StaticClass();
	DefaultPawnClass = nullptr;
	PrimaryActorTick.bCanEverTick = true;
}

void AMNGameMode::StartPlay()
{
	EnsureDirector(EMNLevelId::Marseille);
	Super::StartPlay();
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &AMNGameMode::ReturnToTitle, 0.15f, false);
	if (bShotsPending || MNShotsWereRequested())
	{
		FTimerHandle ShotTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, this, &AMNGameMode::BeginShots, 1.2f, false);
	}
}

void AMNGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bMissionActive && !bMissionEnded)
	{
		Elapsed += DeltaSeconds;
	}
	if (SubtitleLeft > 0.f)
	{
		SubtitleLeft -= DeltaSeconds;
		if (SubtitleLeft <= 0.f)
		{
			SubtitleSpeaker.Reset();
			SubtitleLine.Reset();
		}
	}
}

void AMNGameMode::EnsureDirector(EMNLevelId Level)
{
	if (!Director)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Director = GetWorld()->SpawnActor<AMNLevelDirector>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
	if (!Director)
	{
		return;
	}
	if (Level == EMNLevelId::Training)
	{
		Director->BuildTraining();
	}
	else
	{
		Director->BuildMarseille();
	}
}

void AMNGameMode::Say(const FString& Speaker, const FString& Line, float Seconds)
{
	SubtitleSpeaker = Speaker;
	SubtitleLine = Line;
	SubtitleLeft = Seconds;
}

bool AMNGameMode::IsDone(FName Id) const
{
	return Done.Contains(Id);
}

void AMNGameMode::CompleteObjective(FName Id)
{
	if (Done.Contains(Id))
	{
		return;
	}
	Done.Add(Id);
	WriteCheckpoint();
}

void AMNGameMode::AddDetection() { ++Detections; }
void AMNGameMode::AddKill() { ++Kills; }
void AMNGameMode::AddKnockout() { ++Knockouts; }
void AMNGameMode::AddBodyFound() { ++BodiesFound; }

FString AMNGameMode::ComputeRank() const
{
	if (Kills == 0 && Detections == 0 && BodiesFound == 0)
	{
		return TEXT("Fantôme");
	}
	if (Kills == 0 && Detections <= 2)
	{
		return TEXT("Panthère");
	}
	return TEXT("Assaut");
}

void AMNGameMode::FinishMission()
{
	if (bMissionEnded)
	{
		return;
	}
	if (!IsDone(TEXT("manifest")) || !IsDone(TEXT("tracker")) || !IsDone(TEXT("hostage")))
	{
		Say(TEXT("PHARE"), TEXT("Pas encore. Il manque le manifeste, le traceur ou l'inspecteur."));
		return;
	}
	if (AMNCharacter* Player = Cast<AMNCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		TArray<AActor*> Hostages;
		UGameplayStatics::GetAllActorsOfClass(this, AMNHostage::StaticClass(), Hostages);
		for (AActor* A : Hostages)
		{
			if (A && FVector::Dist(A->GetActorLocation(), Player->GetActorLocation()) > 800.f)
			{
				Say(TEXT("MOREL"), TEXT("Attendez-moi. Je suis juste derrière."));
				return;
			}
		}
	}
	bMissionEnded = true;
	bMissionActive = false;
	RankName = ComputeRank();
	if (RankName == TEXT("Fantôme")) RankLine = TEXT("Ils n'ont rien vu. Le port dort encore.");
	else if (RankName == TEXT("Panthère")) RankLine = TEXT("Des traces, mais la cargaison est à nous.");
	else RankLine = TEXT("Le quai se souviendra de cette nuit.");
	Say(TEXT("PHARE"), TEXT("Je vous vois sur le quai. Embarquez. Fin de contact."));
	if (AMNPlayerController* PC = Cast<AMNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowRating(RankName, RankLine);
	}
}

void AMNGameMode::StartMarseille()
{
	bMissionActive = true;
	bMissionEnded = false;
	Elapsed = 0.f;
	Detections = Kills = Knockouts = BodiesFound = 0;
	Done.Reset();
	RankName.Reset();
	if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
	{
		GI->bKnowsDoorCode = false;
	}
	EnsureDirector(EMNLevelId::Marseille);
	if (AMNPlayerController* PC = Cast<AMNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->StartMission(Director ? Director->PlayerStart() : FVector(0, -900, 120));
	}
	if (Director)
	{
		Director->LogBuildStats(TEXT("Heros"));
	}
	WriteCheckpoint();
}

void AMNGameMode::StartTraining()
{
	bMissionActive = true;
	bMissionEnded = false;
	EnsureDirector(EMNLevelId::Training);
	if (AMNPlayerController* PC = Cast<AMNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->StartMission(Director ? Director->PlayerStart() : FVector(0, -200, 120));
	}
	if (Director)
	{
		Director->LogBuildStats(TEXT("Heros"));
	}
}

void AMNGameMode::EnsureShotHero()
{
	APlayerController* Any = UGameplayStatics::GetPlayerController(this, 0);
	if (!Any)
	{
		UE_LOG(LogMeridien, Warning, TEXT("Build Heros : aucun PlayerController."));
		return;
	}
	AMNCharacter* Hero = Cast<AMNCharacter>(Any->GetPawn());
	if (!Hero)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(this, AMNCharacter::StaticClass(), Found);
		Hero = Found.Num() > 0 ? Cast<AMNCharacter>(Found[0]) : nullptr;
		if (!Hero)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector Loc = Director ? Director->PlayerStart() : FVector(0.f, -400.f, 200.f);
			Hero = GetWorld()->SpawnActor<AMNCharacter>(Loc, FRotator(0.f, 90.f, 0.f), Params);
		}
		if (Hero)
		{
			Any->Possess(Hero);
		}
	}
	if (Hero)
	{
		Hero->SetActorHiddenInGame(false);
		Hero->UpdateCostume();
		const bool bMesh = MNMannequin::HasBody(Hero->GetMesh());
		UE_LOG(LogMeridien, Display, TEXT("Build Heros : %s mesh %s pos %s"),
			*Hero->GetName(),
			bMesh ? *Hero->GetMesh()->GetSkeletalMeshAsset()->GetPathName() : TEXT("ABSENT"),
			*Hero->GetActorLocation().ToCompactString());
	}
	else
	{
		UE_LOG(LogMeridien, Warning, TEXT("Build Heros : spawn echoue."));
	}
}

void AMNGameMode::ReturnToTitle()
{
	bMissionActive = false;
	if (AMNPlayerController* PC = Cast<AMNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		if (Director && Director->TitleCamera)
		{
			PC->SetViewTarget(Director->TitleCamera.Get());
		}
		PC->ShowMainMenu();
	}
}

UMNSaveGame* AMNGameMode::MakeSave() const
{
	UMNSaveGame* Save = Cast<UMNSaveGame>(UGameplayStatics::CreateSaveGameObject(UMNSaveGame::StaticClass()));
	if (!Save)
	{
		return nullptr;
	}
	if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
	{
		Save->Difficulty = GI->Difficulty;
		Save->bKnowsCode = GI->bKnowsDoorCode;
	}
	Save->DoneObjectives = Done;
	Save->Detections = Detections;
	Save->Kills = Kills;
	Save->Knockouts = Knockouts;
	Save->BodiesFound = BodiesFound;
	Save->Elapsed = Elapsed;
	if (AMNCharacter* Player = Cast<AMNCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Save->PlayerLocation = Player->GetActorLocation();
		Save->PlayerRotation = Player->GetControlRotation();
		Save->Health = Player->Health;
		Save->Mag = Player->Mag;
		Save->Reserve = Player->Reserve;
		Save->bDisguised = Player->bDisguised;
	}
	if (Director)
	{
		Director->FillSave(Save);
	}
	return Save;
}

void AMNGameMode::WriteCheckpoint()
{
	if (UMNSaveGame* Save = MakeSave())
	{
		UGameplayStatics::SaveGameToSlot(Save, TEXT("checkpoint"), 0);
	}
}

bool AMNGameMode::LoadCheckpoint()
{
	if (!UGameplayStatics::DoesSaveGameExist(TEXT("checkpoint"), 0))
	{
		StartMarseille();
		return false;
	}
	UMNSaveGame* Save = Cast<UMNSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("checkpoint"), 0));
	if (!Save)
	{
		return false;
	}
	bMissionActive = true;
	bMissionEnded = false;
	ApplySave(Save);
	return true;
}

void AMNGameMode::ApplySave(UMNSaveGame* Save)
{
	Done = Save->DoneObjectives;
	Detections = Save->Detections;
	Kills = Save->Kills;
	Knockouts = Save->Knockouts;
	BodiesFound = Save->BodiesFound;
	Elapsed = Save->Elapsed;
	if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
	{
		GI->Difficulty = Save->Difficulty;
		GI->bKnowsDoorCode = Save->bKnowsCode;
	}
	EnsureDirector(Save->Level == EMNLevelId::Training ? EMNLevelId::Training : EMNLevelId::Marseille);
	if (Director)
	{
		Director->ApplySave(Save);
	}
	if (AMNPlayerController* PC = Cast<AMNPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->StartMission(Save->PlayerLocation);
		if (AMNCharacter* Player = Cast<AMNCharacter>(PC->GetPawn()))
		{
			Player->Health = Save->Health;
			Player->Mag = Save->Mag;
			Player->Reserve = Save->Reserve;
			Player->bDisguised = Save->bDisguised;
			Player->bAlive = true;
		}
	}
}

void AMNGameMode::BeginShots()
{
	if (ShotIndex >= 0 || bShotWarmup)
	{
		return;
	}
	bShotsPending = true;
	bShotWarmup = true;
	ShotWait = 0.f;
	UE_LOG(LogMeridien, Display, TEXT("MN.TakeShots : attente du niveau, des shaders et du streaming."));
	GetWorldTimerManager().SetTimer(ShotTimerHandle, this, &AMNGameMode::PollShotWarmup, 1.f, true);
}

void AMNGameMode::PollShotWarmup()
{
	ShotWait += 1.f;
	const bool bCompiling = GShaderCompilingManager && GShaderCompilingManager->IsCompiling();
	UE_LOG(LogMeridien, Display, TEXT("Warmup captures %.0fs, shaders=%d"), ShotWait, bCompiling ? 1 : 0);
	if (bCompiling && ShotWait >= 8.f && GShaderCompilingManager && !bShadersFlushed)
	{
		bShadersFlushed = true;
		GShaderCompilingManager->FinishAllCompilation();
	}
	if (ShotWait < 8.f || (bCompiling && ShotWait < 75.f))
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(ShotTimerHandle);
	FlushRenderingCommands();
	ShotIndex = 0;
	StageShot();
}

void AMNGameMode::StageShot()
{
	static const TCHAR* Keys[] = {
		TEXT("Title"), TEXT("Docks"), TEXT("Shadow"), TEXT("Night"), TEXT("Takedown"), TEXT("Disguise"), TEXT("Hostage"), TEXT("Rating")
	};
	if (ShotIndex < 0 || ShotIndex >= 8)
	{
		return;
	}
	AMNPlayerController* PC = Cast<AMNPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (ShotIndex == 0)
	{
		ReturnToTitle();
	}
	else if (ShotIndex == 7)
	{
		if (PC) PC->HideMenus();
		Detections = 0;
		Kills = 0;
		Knockouts = 2;
		BodiesFound = 0;
		Elapsed = 754.f;
		if (PC) PC->ShowRating(TEXT("Fantôme"), TEXT("Ils n'ont rien vu. Le port dort encore."));
	}
	else
	{
		bMissionActive = true;
		EnsureShotHero();
		if (PC) PC->HideMenus();
	}
	if (Director)
	{
		Director->PrepareShot(Keys[ShotIndex]);
	}
	GetWorldTimerManager().SetTimer(ShotTimerHandle, this, &AMNGameMode::CaptureShot, 2.f, false);
}

void AMNGameMode::CaptureShot()
{
	static const TCHAR* Names[] = {
		TEXT("01_titre"), TEXT("02_quais"), TEXT("03_ombre"), TEXT("04_vision_nocturne"),
		TEXT("05_neutralisation"), TEXT("06_deguisement"), TEXT("07_otage"), TEXT("08_classement")
	};
	if (ShotIndex < 0 || ShotIndex >= 8)
	{
		return;
	}
	FlushRenderingCommands();
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("Screenshots");
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FString File = Dir / FString(Names[ShotIndex]) + TEXT(".png");
	FScreenshotRequest::RequestScreenshot(File, false, false);
	UE_LOG(LogMeridien, Display, TEXT("Capture : %s"), *File);
	++ShotIndex;
	if (ShotIndex >= 8)
	{
		UE_LOG(LogMeridien, Display, TEXT("Captures terminées dans Saved/Screenshots."));
		return;
	}
	GetWorldTimerManager().SetTimer(ShotTimerHandle, this, &AMNGameMode::StageShot, 0.4f, false);
}
