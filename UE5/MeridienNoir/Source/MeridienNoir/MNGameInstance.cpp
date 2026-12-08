#include "MNGameInstance.h"
#include "MeridienNoir.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

namespace
{
	void SetCVar(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			C->Set(Value, ECVF_SetByGameSetting);
		}
	}

	void SetCVarFloat(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			C->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

void UMNGameInstance::Init()
{
	Super::Init();
	ApplyQuality(Quality);
	ApplyVolume(Volume);
	UE_LOG(LogMeridien, Log, TEXT("Méridien Noir — Éditions Bastien. Qualité par défaut : Moyenne (RTX 2050)."));
}

void UMNGameInstance::ApplyQuality(EMNQuality InQuality)
{
	Quality = InQuality;

	int32 View = 1, AA = 2, Shadow = 2, GI = 1, Refl = 1, PP = 1, Tex = 1, FX = 1;
	float Screen = 75.f;
	int32 LumenDownsample = 32;
	int32 FogGrid = 16;
	int32 HW = 0;
	int32 VSM = 1;
	int32 VolFog = 1;

	switch (InQuality)
	{
	case EMNQuality::Basse:
		View = 0; AA = 1; Shadow = 0; GI = 0; Refl = 0; PP = 0; Tex = 0; FX = 0;
		Screen = 60.f; VSM = 0; VolFog = 0; LumenDownsample = 48;
		break;
	case EMNQuality::Moyenne:
		break;
	case EMNQuality::Elevee:
		View = 2; AA = 3; Shadow = 2; GI = 2; Refl = 2; PP = 2; Tex = 2; FX = 2;
		Screen = 85.f; LumenDownsample = 16; FogGrid = 12;
		break;
	case EMNQuality::Ultra:
		View = 3; AA = 3; Shadow = 3; GI = 3; Refl = 3; PP = 3; Tex = 2; FX = 3;
		Screen = 100.f; LumenDownsample = 8; FogGrid = 8;
		break;
	default:
		break;
	}

	if (GEngine)
	{
		if (UGameUserSettings* S = GEngine->GetGameUserSettings())
		{
			S->SetViewDistanceQuality(View);
			S->SetAntiAliasingQuality(AA);
			S->SetShadowQuality(Shadow);
			S->SetGlobalIlluminationQuality(GI);
			S->SetReflectionQuality(Refl);
			S->SetPostProcessingQuality(PP);
			S->SetTextureQuality(Tex);
			S->SetVisualEffectQuality(FX);
			S->SetFoliageQuality(0);
			S->SetShadingQuality(1);
			S->SetResolutionScaleValueEx(Screen);
			S->SetVSyncEnabled(true);
			S->ApplySettings(false);
		}
	}

	SetCVar(TEXT("r.DynamicGlobalIlluminationMethod"), GI == 0 ? 0 : 1);
	SetCVar(TEXT("r.ReflectionMethod"), Refl == 0 ? 2 : 1);
	SetCVar(TEXT("r.Lumen.HardwareRayTracing"), HW);
	SetCVar(TEXT("r.Lumen.Reflections.HardwareRayTracing"), HW);
	SetCVar(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), LumenDownsample);
	SetCVar(TEXT("r.Shadow.Virtual.Enable"), VSM);
	SetCVar(TEXT("r.Nanite.ProjectEnabled"), 1);
	SetCVar(TEXT("r.AntiAliasingMethod"), 4);
	SetCVarFloat(TEXT("r.ScreenPercentage"), Screen);
	SetCVar(TEXT("r.VolumetricFog"), VolFog);
	SetCVar(TEXT("r.VolumetricFog.GridPixelSize"), FogGrid);
	SetCVar(TEXT("r.Streaming.PoolSize"), 1400);
	SetCVar(TEXT("r.BloomQuality"), InQuality == EMNQuality::Basse ? 2 : 4);
}

void UMNGameInstance::ApplyBrightness(float InBrightness)
{
	Brightness = FMath::Clamp(InBrightness, 0.4f, 2.2f);
}

void UMNGameInstance::ApplyVolume(float InVolume)
{
	Volume = FMath::Clamp(InVolume, 0.f, 1.f);
	FApp::SetVolumeMultiplier(Volume);
}

float UMNGameInstance::SightRange() const
{
	switch (Difficulty)
	{
	case EMNDifficulty::Recrue: return 1400.f;
	case EMNDifficulty::Veteran: return 2400.f;
	case EMNDifficulty::Fantome: return 2800.f;
	default: return 1900.f;
	}
}

float UMNGameInstance::DetectRate() const
{
	switch (Difficulty)
	{
	case EMNDifficulty::Recrue: return 0.35f;
	case EMNDifficulty::Veteran: return 0.85f;
	case EMNDifficulty::Fantome: return 1.15f;
	default: return 0.55f;
	}
}

int32 UMNGameInstance::StartingReserve() const
{
	switch (Difficulty)
	{
	case EMNDifficulty::Recrue: return 36;
	case EMNDifficulty::Veteran: return 12;
	case EMNDifficulty::Fantome: return 6;
	default: return 24;
	}
}

bool UMNGameInstance::ShowHints() const
{
	return Difficulty == EMNDifficulty::Recrue;
}

const TCHAR* UMNGameInstance::DoorCode()
{
	return TEXT("7421");
}
