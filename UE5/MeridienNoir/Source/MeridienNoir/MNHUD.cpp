#include "MNHUD.h"
#include "MNCharacter.h"
#include "MNGameMode.h"
#include "MNLevelDirector.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

void AMNHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine)
	{
		return;
	}
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this));
	AMNCharacter* Player = Cast<AMNCharacter>(GetOwningPawn());
	if (!Mode || !Mode->bMissionActive || !Player)
	{
		return;
	}

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	DrawRect(FLinearColor(0.01f, 0.012f, 0.016f, 0.45f), 16.f, 12.f, 460.f, 150.f);
	const TCHAR* Title = Mode->Director && Mode->Director->LevelId == EMNLevelId::Training
		? TEXT("ENTRAÎNEMENT — SAINT-MAXIMIN")
		: TEXT("CHAPITRE 1 — VIEUX-PORT");
	DrawText(Title, FLinearColor(0.95f, 0.75f, 0.4f), 28.f, 20.f, Small, 1.1f);

	if (Mode->Director && Mode->Director->LevelId == EMNLevelId::Training)
	{
		DrawText(Mode->Director->TrainingPrompt, FLinearColor::White, 28.f, 48.f, Font, 1.f);
	}
	else
	{
		auto Line = [&](float Y, FName Id, const TCHAR* Label)
		{
			const bool bDone = Mode->IsDone(Id);
			DrawText(FString::Printf(TEXT("%s   %s"), bDone ? TEXT("●") : TEXT("○"), Label),
				bDone ? FLinearColor(0.55f, 0.54f, 0.5f) : FLinearColor(0.93f, 0.91f, 0.86f),
				28.f, Y, Small, 1.05f);
		};
		Line(46.f, TEXT("infiltrate"), TEXT("Infiltrer les quais"));
		Line(66.f, TEXT("manifest"), TEXT("Photographier le manifeste"));
		Line(86.f, TEXT("tracker"), TEXT("Poser le traceur sur MR-14"));
		Line(106.f, TEXT("hostage"), TEXT("Libérer l'inspecteur Morel"));
		Line(126.f, TEXT("exfil"), TEXT("Exfiltrer par le canot"));
	}

	const FString Prompt = Player->GetPrompt();
	if (!Prompt.IsEmpty())
	{
		DrawText(Prompt, FLinearColor(0.95f, 0.92f, 0.86f), W * 0.5f - 220.f, H - 70.f, Font, 1.f);
	}

	DrawText(TEXT("LUMIÈRE"), FLinearColor(0.75f, 0.72f, 0.65f), 28.f, H - 130.f, Small, 1.f);
	DrawRect(FLinearColor(1, 1, 1, 0.08f), 28.f, H - 108.f, 160.f, 8.f);
	DrawRect(FLinearColor(0.95f, 0.72f, 0.35f), 28.f, H - 108.f, 160.f * Player->LightExposure, 8.f);
	DrawText(TEXT("BRUIT"), FLinearColor(0.75f, 0.72f, 0.65f), 28.f, H - 96.f, Small, 1.f);
	DrawRect(FLinearColor(1, 1, 1, 0.08f), 28.f, H - 74.f, 160.f, 8.f);
	DrawRect(FLinearColor(0.85f, 0.3f, 0.25f), 28.f, H - 74.f, 160.f * Player->NoiseLevel, 8.f);
	if (Player->bDisguised)
	{
		DrawText(TEXT("SOUPÇON"), FLinearColor(0.95f, 0.6f, 0.3f), 28.f, H - 62.f, Small, 1.f);
		DrawRect(FLinearColor(0.95f, 0.55f, 0.2f), 28.f, H - 42.f, 160.f * Player->Suspicion, 8.f);
	}
	if (Player->bAiming || Player->Mag < 12)
	{
		const FString Ammo = Player->bReloading ? TEXT("Rechargement") : FString::Printf(TEXT("%d  |  %d"), Player->Mag, Player->Reserve);
		DrawText(Ammo, FLinearColor::White, W - 160.f, H - 70.f, Font, 1.f);
	}
	if (Player->Health < 99.f)
	{
		DrawRect(FLinearColor(0.75f, 0.16f, 0.14f), W - 188.f, H - 28.f, 160.f * (Player->Health / 100.f), 8.f);
	}
	if (!Mode->SubtitleLine.IsEmpty())
	{
		DrawRect(FLinearColor(0.02f, 0.02f, 0.025f, 0.72f), W * 0.5f - 360.f, H - 160.f, 720.f, 64.f);
		if (!Mode->SubtitleSpeaker.IsEmpty())
		{
			DrawText(Mode->SubtitleSpeaker, FLinearColor(0.93f, 0.72f, 0.38f), W * 0.5f - 340.f, H - 154.f, Small, 1.f);
		}
		DrawText(Mode->SubtitleLine, FLinearColor(0.94f, 0.93f, 0.9f), W * 0.5f - 340.f, H - 132.f, Small, 1.05f);
	}
}
