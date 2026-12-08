#include "MNPlayerController.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Styling/CoreStyle.h"
#include "MNCharacter.h"
#include "MNGameInstance.h"
#include "MNGameMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FSlateFontInfo MenuFont(int32 Size)
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size);
	}

	TSharedRef<SButton> MenuButton(const FString& Label, TFunction<void()> Click)
	{
		return SNew(SButton)
			.OnClicked_Lambda([Click]()
			{
				Click();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(MenuFont(20))
				.ColorAndOpacity(FLinearColor(0.95f, 0.92f, 0.86f))
			];
	}
}

AMNPlayerController::AMNPlayerController()
{
	bShowMouseCursor = true;
}

void AMNPlayerController::BeginPlay()
{
	Super::BeginPlay();
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
}

void AMNPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AMNPlayerController::TogglePause);
		InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &AMNPlayerController::TogglePause);
	}
}

void AMNPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UMNGameInstance* GI = GetGameInstance<UMNGameInstance>();
	if (!GI)
	{
		return;
	}
	const float Stick = FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_LeftX)) + FMath::Abs(GetInputAnalogKeyState(EKeys::Gamepad_RightX));
	if (Stick > 0.25f || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
	{
		GI->bUsingGamepad = true;
	}
	else if (WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::W) || WasInputKeyJustPressed(EKeys::Z))
	{
		GI->bUsingGamepad = false;
	}
}

void AMNPlayerController::CloseMenu()
{
	if (ActiveWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(ActiveWidget.ToSharedRef());
	}
	ActiveWidget.Reset();
	bMenuOpen = false;
}

void AMNPlayerController::HideMenus()
{
	CloseMenu();
	bShowMouseCursor = false;
	FInputModeGameOnly Mode;
	SetInputMode(Mode);
}

void AMNPlayerController::ShowMainMenu()
{
	CloseMenu();
	bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	SetInputMode(Mode);
	bMenuOpen = true;
	const bool bHasSave = UGameplayStatics::DoesSaveGameExist(TEXT("checkpoint"), 0);
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(4)[SNew(STextBlock).Text(FText::FromString(TEXT("CELLULE ARGUS"))).Font(MenuFont(16)).ColorAndOpacity(FLinearColor(0.9f, 0.7f, 0.35f))]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)[SNew(STextBlock).Text(FText::FromString(TEXT("MÉRIDIEN NOIR"))).Font(MenuFont(48)).ColorAndOpacity(FLinearColor(0.96f, 0.93f, 0.86f))]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)[SNew(STextBlock).Text(FText::FromString(TEXT("Chapitre I — Marseille, Vieux-Port"))).Font(MenuFont(18))]
		+ SVerticalBox::Slot().AutoHeight().Padding(12)[MenuButton(TEXT("Nouvelle partie"), [this]()
			{
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode()))
				{
					HideMenus();
					Mode->StartMarseille();
				}
			})]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)[MenuButton(TEXT("Entraînement"), [this]()
			{
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode()))
				{
					HideMenus();
					Mode->StartTraining();
				}
			})]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)[MenuButton(TEXT("Options"), [this]() { ShowOptions(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)[MenuButton(TEXT("Quitter"), []() { FGenericPlatformMisc::RequestExit(false); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(20)[SNew(STextBlock).Text(FText::FromString(TEXT("Éditions Bastien"))).Font(MenuFont(14)).ColorAndOpacity(FLinearColor(0.75f, 0.72f, 0.64f))];

	if (bHasSave)
	{
		Box->InsertSlot(4).AutoHeight().Padding(4)[MenuButton(TEXT("Continuer"), [this]()
		{
			if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode()))
			{
				HideMenus();
				Mode->LoadCheckpoint();
			}
		})];
	}

	ActiveWidget = SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SBorder).BorderBackgroundColor(FLinearColor(0.01f, 0.012f, 0.02f, 0.55f))]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(72.f)[Box];

	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(ActiveWidget.ToSharedRef(), 50);
	}
}

void AMNPlayerController::ShowOptions()
{
	CloseMenu();
	bMenuOpen = true;
	bShowMouseCursor = true;
	UMNGameInstance* GI = GetGameInstance<UMNGameInstance>();
	const float Bright = GI ? GI->Brightness : 1.15f;
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 i = 0; i < 8; ++i)
	{
		const float V = i / 7.f;
		Row->AddSlot().AutoWidth().Padding(2)[SNew(SBox).WidthOverride(36).HeightOverride(28)[SNew(SBorder).BorderBackgroundColor(FLinearColor(V, V, V, 1.f))]];
	}
	ActiveWidget = SNew(SBorder).BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.025f, 0.88f)).Padding(28)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Options"))).Font(MenuFont(32))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)[SNew(STextBlock).Text(FText::FromString(TEXT("Luminosité — vous devez distinguer chaque bande.")) ).Font(MenuFont(16))]
		+ SVerticalBox::Slot().AutoHeight()[Row]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
		[
			SNew(SSlider)
			.MinValue(0.5f).MaxValue(2.f).Value(Bright)
			.OnValueChanged_Lambda([GI](float V) { if (GI) GI->ApplyBrightness(V); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[MenuButton(TEXT("Qualité : Basse"), [GI]() { if (GI) GI->ApplyQuality(EMNQuality::Basse); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Qualité : Moyenne (défaut 2050)"), [GI]() { if (GI) GI->ApplyQuality(EMNQuality::Moyenne); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Qualité : Élevée"), [GI]() { if (GI) GI->ApplyQuality(EMNQuality::Elevee); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Qualité : Ultra"), [GI]() { if (GI) GI->ApplyQuality(EMNQuality::Ultra); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[MenuButton(TEXT("Difficulté : Recrue"), [GI]() { if (GI) GI->Difficulty = EMNDifficulty::Recrue; })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Difficulté : Agent"), [GI]() { if (GI) GI->Difficulty = EMNDifficulty::Agent; })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Difficulté : Vétéran"), [GI]() { if (GI) GI->Difficulty = EMNDifficulty::Veteran; })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Difficulté : Fantôme"), [GI]() { if (GI) GI->Difficulty = EMNDifficulty::Fantome; })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[MenuButton(TEXT("Inverser l'axe Y"), [GI]() { if (GI) GI->bInvertY = !GI->bInvertY; })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)[MenuButton(TEXT("Retour"), [this]() { ShowMainMenu(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[SNew(STextBlock).Text(FText::FromString(TEXT("ZQSD et WASD. Manette : Croix, Rond, Carré, Triangle, L1, R1, L2, R2. Éditions Bastien."))).Font(MenuFont(13)).AutoWrapText(true)]
	];
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(ActiveWidget.ToSharedRef(), 60);
	}
}

void AMNPlayerController::ShowPause()
{
	if (!bMissionPawn) return;
	CloseMenu();
	bMenuOpen = true;
	bShowMouseCursor = true;
	SetPause(true);
	FInputModeGameAndUI Mode;
	SetInputMode(Mode);
	ActiveWidget = SNew(SBorder).BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.8f)).Padding(36)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("Pause"))).Font(MenuFont(36))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[MenuButton(TEXT("Reprendre"), [this]() { HideMenus(); SetPause(false); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Sauvegarder"), [this]()
			{
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode())) Mode->WriteCheckpoint();
			})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Charger"), [this]()
			{
				HideMenus();
				SetPause(false);
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode())) Mode->LoadCheckpoint();
			})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Abandonner"), [this]()
			{
				SetPause(false);
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode())) Mode->ReturnToTitle();
			})]
	];
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(ActiveWidget.ToSharedRef(), 70);
	}
}

void AMNPlayerController::ShowRating(const FString& Rank, const FString& Line)
{
	CloseMenu();
	bMenuOpen = true;
	bShowMouseCursor = true;
	SetPause(true);
	AMNGameMode* GM = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode());
	const FString Stats = GM
		? FString::Printf(TEXT("Détections : %d\nNeutralisations : %d\nAssommages : %d\nCorps découverts : %d\nTemps : %02d:%02d"),
			GM->Detections, GM->Kills, GM->Knockouts, GM->BodiesFound, int32(GM->Elapsed) / 60, int32(GM->Elapsed) % 60)
		: FString();
	ActiveWidget = SNew(SBorder).BorderBackgroundColor(FLinearColor(0.01f, 0.012f, 0.016f, 0.82f)).Padding(48)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("FIN DE MISSION"))).Font(MenuFont(14)).ColorAndOpacity(FLinearColor(0.8f, 0.75f, 0.6f))]
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Rank)).Font(MenuFont(64)).ColorAndOpacity(FLinearColor(0.95f, 0.84f, 0.5f))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[SNew(STextBlock).Text(FText::FromString(Line)).Font(MenuFont(18))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)[SNew(STextBlock).Text(FText::FromString(Stats)).Font(MenuFont(16))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)[MenuButton(TEXT("Rejouer le chapitre"), [this]()
			{
				SetPause(false);
				HideMenus();
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode())) Mode->StartMarseille();
			})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)[MenuButton(TEXT("Menu principal"), [this]()
			{
				SetPause(false);
				if (AMNGameMode* Mode = Cast<AMNGameMode>(GetWorld()->GetAuthGameMode())) Mode->ReturnToTitle();
			})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 20)[SNew(STextBlock).Text(FText::FromString(TEXT("Éditions Bastien"))).Font(MenuFont(14))]
	];
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(ActiveWidget.ToSharedRef(), 80);
	}
}

void AMNPlayerController::StartMission(const FVector& InSpawnLocation)
{
	HideMenus();
	SetPause(false);
	AMNCharacter* PawnChar = Cast<AMNCharacter>(GetPawn());
	if (!PawnChar)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		PawnChar = GetWorld()->SpawnActor<AMNCharacter>(InSpawnLocation, FRotator(0.f, 90.f, 0.f), Params);
		if (PawnChar)
		{
			Possess(PawnChar);
		}
	}
	else
	{
		PawnChar->SetActorLocation(InSpawnLocation);
		PawnChar->bAlive = true;
		PawnChar->Health = 100.f;
	}
	bMissionPawn = true;
	SetViewTarget(PawnChar);
	bShowMouseCursor = false;
	FInputModeGameOnly GameOnly;
	SetInputMode(GameOnly);
}

void AMNPlayerController::TogglePause()
{
	if (!bMissionPawn)
	{
		return;
	}
	if (bMenuOpen)
	{
		HideMenus();
		SetPause(false);
	}
	else
	{
		ShowPause();
	}
}
