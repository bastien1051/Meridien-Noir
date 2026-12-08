#include "MNLevelDirector.h"
#include "MNCharacter.h"
#include "MNGameMode.h"
#include "MNGuard.h"
#include "MNHostage.h"
#include "MNInteractPoint.h"
#include "MNSaveGame.h"
#include "MNShootableLight.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

AMNLevelDirector::AMNLevelDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMesh* AMNLevelDirector::CubeMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

UStaticMesh* AMNLevelDirector::CylinderMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
}

UStaticMesh* AMNLevelDirector::SphereMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
}

void AMNLevelDirector::ApplyColor(UPrimitiveComponent* Comp, const FLinearColor& Color)
{
	if (!Comp)
	{
		return;
	}
	if (UMaterialInterface* GameMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Surface.M_Surface")))
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GameMat, Comp);
		MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Comp->SetMaterial(0, MID);
		return;
	}
	if (UMaterialInterface* Base = Comp->GetMaterial(0))
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Comp);
		MID->SetVectorParameterValue(TEXT("Color"), FVector(Color.R, Color.G, Color.B));
		MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Comp->SetMaterial(0, MID);
	}
}

AActor* AMNLevelDirector::SpawnMesh(const FVector& Loc, const FVector& Scale, const FRotator& Rot, UStaticMesh* Mesh, const FLinearColor& Color, bool bBlock)
{
	if (!Mesh)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Loc, Rot, Params);
	if (!Actor)
	{
		return nullptr;
	}
	Actor->SetMobility(EComponentMobility::Static);
	if (UStaticMeshComponent* SMC = Actor->GetStaticMeshComponent())
	{
		SMC->SetStaticMesh(Mesh);
		SMC->SetWorldScale3D(Scale);
		if (!bBlock)
		{
			SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		ApplyColor(SMC, Color);
	}
	Spawned.Add(Actor);
	return Actor;
}

AMNShootableLight* AMNLevelDirector::SpawnLamp(const FName& Id, const FVector& Loc, bool bShadow)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMNShootableLight* Lamp = GetWorld()->SpawnActor<AMNShootableLight>(Loc, FRotator::ZeroRotator, Params);
	if (!Lamp)
	{
		return nullptr;
	}
	Lamp->LightId = Id;
	Lamp->bCastShadow = bShadow;
	Lamp->SetLit(true);
	Spawned.Add(Lamp);
	return Lamp;
}

AMNGuard* AMNLevelDirector::SpawnGuard(const FName& Id, const FString& Name, const FVector& Loc, const TArray<FVector>& Path, bool bEnf, bool bCiv, bool bCode, bool bDummy)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AMNGuard* Guard = GetWorld()->SpawnActor<AMNGuard>(Loc + FVector(0, 0, 90.f), FRotator::ZeroRotator, Params);
	if (!Guard)
	{
		return nullptr;
	}
	Guard->GuardId = Id;
	Guard->Callsign = Name;
	Guard->bEnforcer = bEnf;
	Guard->bCivilian = bCiv;
	Guard->bKnowsCode = bCode;
	Guard->bTrainingDummy = bDummy;
	Guard->Patrol = Path;
	Guard->LastKnown = Loc;
	Spawned.Add(Guard);
	return Guard;
}

AMNInteractPoint* AMNLevelDirector::SpawnPoint(EMNInteractKind Kind, const FName& Id, const FVector& Loc, const FText& Prompt)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMNInteractPoint* Point = GetWorld()->SpawnActor<AMNInteractPoint>(Loc, FRotator::ZeroRotator, Params);
	if (!Point)
	{
		return nullptr;
	}
	Point->Kind = Kind;
	Point->PointId = Id;
	Point->Prompt = Prompt;
	Spawned.Add(Point);
	return Point;
}

void AMNLevelDirector::SpawnSky()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ADirectionalLight* Moon = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0, 0, 800), FRotator(-38.f, 40.f, 0.f), Params);
	if (Moon)
	{
		Moon->SetMobility(EComponentMobility::Movable);
		Moon->GetLightComponent()->SetIntensity(10.f);
		Moon->GetLightComponent()->SetLightColor(FLinearColor(0.72f, 0.82f, 1.f));
		Moon->GetLightComponent()->SetCastShadows(true);
		if (UDirectionalLightComponent* Dir = Cast<UDirectionalLightComponent>(Moon->GetLightComponent()))
		{
			Dir->SetAtmosphereSunLight(true);
		}
		Spawned.Add(Moon);
	}

	ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Sky && Sky->GetLightComponent())
	{
		Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sky->GetLightComponent()->SetIntensity(2.4f);
		Sky->GetLightComponent()->SetLightColor(FLinearColor(0.55f, 0.68f, 0.95f));
		Sky->GetLightComponent()->SetLowerHemisphereColor(FLinearColor(0.18f, 0.16f, 0.14f));
		Sky->GetLightComponent()->bLowerHemisphereIsBlack = false;
		Sky->GetLightComponent()->SetRealTimeCapture(false);
		Sky->GetLightComponent()->RecaptureSky();
		Spawned.Add(Sky);
	}

	AExponentialHeightFog* FogActor = GetWorld()->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (FogActor)
	{
		UExponentialHeightFogComponent* Fog = FogActor->GetComponent();
		Fog->SetFogDensity(0.008f);
		Fog->SetFogHeightFalloff(0.18f);
		Fog->SetFogInscatteringColor(FLinearColor(0.45f, 0.4f, 0.34f));
		Fog->SetVolumetricFog(true);
		Fog->VolumetricFogDistance = 5000.f;
		Fog->VolumetricFogExtinctionScale = 0.35f;
		Spawned.Add(FogActor);
	}

	AActor* Atmo = GetWorld()->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Atmo)
	{
		USkyAtmosphereComponent* Comp = NewObject<USkyAtmosphereComponent>(Atmo);
		Comp->RegisterComponent();
		Atmo->SetRootComponent(Comp);
		Spawned.Add(Atmo);
	}

	APostProcessVolume* PP = GetWorld()->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (PP)
	{
		PP->bUnbound = true;
		PP->Settings.bOverride_AutoExposureBias = true;
		PP->Settings.AutoExposureBias = 1.05f;
		PP->Settings.bOverride_AutoExposureMinBrightness = true;
		PP->Settings.AutoExposureMinBrightness = 0.7f;
		PP->Settings.bOverride_AutoExposureMaxBrightness = true;
		PP->Settings.AutoExposureMaxBrightness = 3.f;
		PP->Settings.bOverride_BloomIntensity = true;
		PP->Settings.BloomIntensity = 0.55f;
		PP->Settings.bOverride_BloomThreshold = true;
		PP->Settings.BloomThreshold = 0.7f;
		PP->Settings.bOverride_VignetteIntensity = true;
		PP->Settings.VignetteIntensity = 0.25f;
		Spawned.Add(PP);
	}

	TitleCamera = GetWorld()->SpawnActor<ACameraActor>(FVector(1800.f, -400.f, 900.f), FRotator(-12.f, 70.f, 0.f), Params);
	if (TitleCamera)
	{
		TitleCamera->GetCameraComponent()->SetFieldOfView(55.f);
		Spawned.Add(TitleCamera);
	}
}

void AMNLevelDirector::ClearSpawned()
{
	for (AActor* A : Spawned)
	{
		if (IsValid(A))
		{
			A->Destroy();
		}
	}
	Spawned.Reset();
	TitleCamera = nullptr;
	TrainingStep = 0;
	bTrainingDone = false;
	TrainingPrompt.Reset();
}

void AMNLevelDirector::BuildMarseille()
{
	ClearSpawned();
	LevelId = EMNLevelId::Marseille;
	StartLocation = FVector(0.f, -900.f, 120.f);
	SpawnSky();

	const FLinearColor Asphalt(0.11f, 0.115f, 0.12f);
	const FLinearColor Concrete(0.22f, 0.22f, 0.23f);
	const FLinearColor Red(0.28f, 0.08f, 0.07f);
	const FLinearColor Blue(0.08f, 0.12f, 0.2f);
	const FLinearColor Green(0.08f, 0.16f, 0.1f);
	const FLinearColor Steel(0.16f, 0.17f, 0.18f);
	const FLinearColor Wood(0.22f, 0.14f, 0.08f);
	const FLinearColor Water(0.02f, 0.04f, 0.06f);

	SpawnMesh(FVector(0.f, 1800.f, -20.f), FVector(90.f, 70.f, 0.4f), FRotator::ZeroRotator, CubeMesh(), Asphalt, true);
	SpawnMesh(FVector(0.f, 7200.f, -80.f), FVector(120.f, 40.f, 0.2f), FRotator::ZeroRotator, CubeMesh(), Water, false);

	SpawnMesh(FVector(-220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(0.f, -620.f, 160.f), FVector(4.4f, 0.4f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);

	SpawnMesh(FVector(-1600.f, 200.f, 120.f), FVector(18.f, 0.2f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true);
	SpawnMesh(FVector(200.f, 200.f, 120.f), FVector(6.f, 0.2f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true);
	SpawnMesh(FVector(1400.f, 200.f, 120.f), FVector(10.f, 0.2f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true);

	SpawnMesh(FVector(-100.f, 1400.f, 125.f), FVector(6.2f, 2.4f, 2.5f), FRotator::ZeroRotator, CubeMesh(), Red, true);
	SpawnMesh(FVector(-100.f, 2100.f, 125.f), FVector(6.2f, 2.4f, 2.5f), FRotator::ZeroRotator, CubeMesh(), Blue, true);
	SpawnMesh(FVector(200.f, 2600.f, 125.f), FVector(5.f, 2.4f, 2.5f), FRotator::ZeroRotator, CubeMesh(), Green, true);
	SpawnMesh(FVector(200.f, 2600.f, 370.f), FVector(5.f, 2.4f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true);
	SpawnMesh(FVector(80.f, 2300.f, 125.f), FVector(6.f, 2.4f, 2.5f), FRotator::ZeroRotator, CubeMesh(), Red, true);

	SpawnMesh(FVector(700.f, 200.f, 55.f), FVector(1.1f, 1.1f, 1.1f), FRotator::ZeroRotator, CubeMesh(), Wood, true);
	SpawnMesh(FVector(860.f, 1600.f, 55.f), FVector(1.2f, 1.2f, 1.1f), FRotator::ZeroRotator, CubeMesh(), Wood, true);
	SpawnMesh(FVector(-900.f, 2400.f, 60.f), FVector(1.8f, 1.2f, 1.1f), FRotator::ZeroRotator, CubeMesh(), Steel, true);

	SpawnMesh(FVector(2400.f, 1600.f, 700.f), FVector(0.5f, 0.5f, 14.f), FRotator::ZeroRotator, CubeMesh(), Steel, true);
	SpawnMesh(FVector(1800.f, 1600.f, 1350.f), FVector(12.f, 0.35f, 0.35f), FRotator::ZeroRotator, CubeMesh(), Steel, false);
	SpawnMesh(FVector(1200.f, 4200.f, 80.f), FVector(3.6f, 1.4f, 0.7f), FRotator::ZeroRotator, CubeMesh(), Wood, true);

	SpawnMesh(FVector(-1800.f, 2500.f, 160.f), FVector(12.f, 0.3f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(-1800.f, 3400.f, 160.f), FVector(12.f, 0.3f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(-2400.f, 2950.f, 160.f), FVector(0.3f, 9.f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(-1200.f, 2300.f, 160.f), FVector(0.3f, 3.5f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(-1200.f, 3300.f, 160.f), FVector(0.3f, 2.2f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(-1800.f, 2950.f, 330.f), FVector(12.f, 9.f, 0.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true);
	SpawnMesh(FVector(-1900.f, 2200.f, 45.f), FVector(1.6f, 0.8f, 0.8f), FRotator::ZeroRotator, CubeMesh(), Wood, true);

	SpawnMesh(FVector(400.f, 8200.f, 200.f), FVector(28.f, 18.f, 8.f), FRotator::ZeroRotator, SphereMesh(), Concrete, false);
	SpawnMesh(FVector(400.f, 8600.f, 900.f), FVector(7.f, 10.f, 4.f), FRotator::ZeroRotator, CubeMesh(), Concrete, false);
	SpawnMesh(FVector(400.f, 9000.f, 1400.f), FVector(3.f, 3.f, 9.f), FRotator::ZeroRotator, CubeMesh(), Concrete, false);
	SpawnMesh(FVector(400.f, 9000.f, 1900.f), FVector(2.2f, 2.2f, 2.2f), FRotator::ZeroRotator, SphereMesh(), FLinearColor(0.5f, 0.48f, 0.4f), false);

	APointLight* Church = GetWorld()->SpawnActor<APointLight>(FVector(400.f, 9100.f, 1500.f), FRotator::ZeroRotator);
	if (Church)
	{
		if (UPointLightComponent* ChurchLight = Cast<UPointLightComponent>(Church->GetLightComponent()))
		{
			ChurchLight->SetIntensity(12000.f);
			ChurchLight->SetAttenuationRadius(2500.f);
			ChurchLight->SetLightColor(FLinearColor(1.f, 0.82f, 0.55f));
		}
		Spawned.Add(Church);
	}

	auto Label = [this](const FString& Text, const FVector& Loc, const FRotator& Rot)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* Holder = GetWorld()->SpawnActor<AActor>(Loc, Rot, Params);
		if (!Holder) return;
		UTextRenderComponent* TR = NewObject<UTextRenderComponent>(Holder);
		TR->RegisterComponent();
		Holder->SetRootComponent(TR);
		TR->SetText(FText::FromString(Text));
		TR->SetWorldSize(42.f);
		TR->SetTextRenderColor(FColor(255, 196, 90));
		TR->SetHorizontalAlignment(EHTA_Center);
		Spawned.Add(Holder);
	};
	Label(TEXT("PORT DE MARSEILLE"), FVector(-400.f, 160.f, 280.f), FRotator(0.f, 90.f, 0.f));
	Label(TEXT("MR-14"), FVector(400.f, 2300.f, 180.f), FRotator(0.f, 0.f, 0.f));
	Label(TEXT("GROUPE MERIDIEN"), FVector(-1160.f, 2500.f, 240.f), FRotator(0.f, 180.f, 0.f));
	Label(TEXT("QUAI 4"), FVector(1500.f, 800.f, 220.f), FRotator(0.f, 180.f, 0.f));
	Label(TEXT("CASSANDRE"), FVector(-80.f, 1400.f, 220.f), FRotator(0.f, 90.f, 0.f));

	SpawnLamp(TEXT("apron"), FVector(120.f, -200.f, 0.f), true);
	SpawnLamp(TEXT("gate"), FVector(-600.f, 80.f, 0.f), true);
	SpawnLamp(TEXT("yard"), FVector(200.f, 1800.f, 0.f), true);
	SpawnLamp(TEXT("prom"), FVector(1300.f, 2200.f, 0.f), false);
	SpawnLamp(TEXT("dock"), FVector(1400.f, 4000.f, 0.f), false);
	SpawnLamp(TEXT("office"), FVector(-1900.f, 2300.f, 40.f), false);

	SpawnGuard(TEXT("approach"), TEXT("Rondier"), FVector(-200.f, -200.f, 0.f),
		{ FVector(-400.f, -300.f, 0.f), FVector(400.f, -300.f, 0.f), FVector(400.f, 50.f, 0.f), FVector(-400.f, 50.f, 0.f) },
		false, false, false, false);
	SpawnGuard(TEXT("docker"), TEXT("Docker"), FVector(650.f, -100.f, 0.f), {}, false, true, false, false);
	SpawnGuard(TEXT("enforcer"), TEXT("Contrôleur"), FVector(-500.f, 450.f, 0.f), {}, true, false, false, false);
	SpawnGuard(TEXT("west"), TEXT("Sentinelle ouest"), FVector(-900.f, 1200.f, 0.f),
		{ FVector(-900.f, 1000.f, 0.f), FVector(-900.f, 2200.f, 0.f), FVector(-900.f, 3000.f, 0.f) },
		false, false, false, false);
	SpawnGuard(TEXT("prom"), TEXT("Sentinelle quai"), FVector(1200.f, 1400.f, 0.f),
		{ FVector(1200.f, 1200.f, 0.f), FVector(1200.f, 2600.f, 0.f), FVector(1200.f, 3600.f, 0.f) },
		false, false, false, false);
	SpawnGuard(TEXT("office"), TEXT("Brigadier"), FVector(-1700.f, 2400.f, 0.f),
		{ FVector(-1600.f, 2300.f, 0.f), FVector(-2100.f, 2300.f, 0.f), FVector(-1900.f, 2500.f, 0.f) },
		false, false, true, false);

	FActorSpawnParameters HParams;
	HParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AMNHostage* Hostage = GetWorld()->SpawnActor<AMNHostage>(FVector(-2000.f, 3200.f, 100.f), FRotator(0.f, 90.f, 0.f), HParams);
	if (Hostage)
	{
		Spawned.Add(Hostage);
	}

	SpawnPoint(EMNInteractKind::Manifest, TEXT("manifest"), FVector(-1900.f, 2150.f, 110.f), FText::FromString(TEXT("Photographier le manifeste")));
	SpawnPoint(EMNInteractKind::Tracker, TEXT("tracker"), FVector(380.f, 2300.f, 120.f), FText::FromString(TEXT("Poser le traceur sur MR-14")));
	SpawnPoint(EMNInteractKind::Hostage, TEXT("hostage"), FVector(-2000.f, 3100.f, 110.f), FText::FromString(TEXT("Libérer l'inspecteur")));
	SpawnPoint(EMNInteractKind::Door, TEXT("door"), FVector(-1250.f, 2500.f, 110.f), FText::FromString(TEXT("Composer le code")));
	SpawnPoint(EMNInteractKind::Exfil, TEXT("exfil"), FVector(1200.f, 4200.f, 120.f), FText::FromString(TEXT("Embarquer")));
	SpawnPoint(EMNInteractKind::HideSpot, TEXT("hide"), FVector(-900.f, 2400.f, 80.f), FText::FromString(TEXT("Cachette")));
	SpawnPoint(EMNInteractKind::Outfit, TEXT("outfit"), FVector(650.f, -40.f, 100.f), FText::FromString(TEXT("Enfiler la tenue")));

	if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Mode->Say(TEXT("PHARE"), TEXT("Mathis, ici Phare. Vieux-Port, nuit. Le Groupe Méridien fait transiter Cassandre dans le conteneur MR-14."));
		Mode->Say(TEXT("PHARE"), TEXT("Manifeste, traceur, et l'inspecteur Morel. Le docker a une tenue. Le contrôleur du portail n'est pas dupe. Canot à l'est."));
	}
}

void AMNLevelDirector::BuildTraining()
{
	ClearSpawned();
	LevelId = EMNLevelId::Training;
	StartLocation = FVector(0.f, -200.f, 120.f);
	SpawnSky();
	const FLinearColor Rock(0.2f, 0.19f, 0.18f);
	const FLinearColor Wood(0.25f, 0.16f, 0.09f);
	SpawnMesh(FVector(0.f, 2000.f, -20.f), FVector(16.f, 50.f, 0.4f), FRotator::ZeroRotator, CubeMesh(), Rock, true);
	SpawnMesh(FVector(-700.f, 2000.f, 300.f), FVector(1.2f, 50.f, 6.f), FRotator::ZeroRotator, CubeMesh(), Rock, true);
	SpawnMesh(FVector(700.f, 2000.f, 300.f), FVector(1.2f, 50.f, 6.f), FRotator::ZeroRotator, CubeMesh(), Rock, true);
	SpawnMesh(FVector(0.f, 800.f, 150.f), FVector(4.f, 3.f, 0.6f), FRotator::ZeroRotator, CubeMesh(), Rock, true);
	SpawnMesh(FVector(180.f, 1800.f, 100.f), FVector(0.4f, 3.f, 2.f), FRotator::ZeroRotator, CubeMesh(), Rock, true);
	SpawnMesh(FVector(0.f, 2400.f, 55.f), FVector(1.3f, 1.3f, 1.15f), FRotator::ZeroRotator, CubeMesh(), Wood, true);
	SpawnLamp(TEXT("train"), FVector(0.f, 3400.f, 0.f), true);
	SpawnGuard(TEXT("dummy"), TEXT("Mannequin"), FVector(0.f, 4600.f, 0.f), {}, false, false, false, true);
	TrainingPrompt = TEXT("Avancez jusqu'au fond de la carrière.");
}

void AMNLevelDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this));
	AMNCharacter* Player = Cast<AMNCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Mode || !Mode->bMissionActive || !Player || !Player->bAlive)
	{
		return;
	}
	if (LevelId == EMNLevelId::Marseille)
	{
		if (!Mode->IsDone(TEXT("infiltrate")) && Player->GetActorLocation().Y > 500.f)
		{
			Mode->CompleteObjective(TEXT("infiltrate"));
			Mode->Say(TEXT("PHARE"), TEXT("Tu es dans l'enceinte. Les projecteurs sont à eux. L'ombre est à toi."));
		}
	}
	else if (LevelId == EMNLevelId::Training && !bTrainingDone)
	{
		const float Y = Player->GetActorLocation().Y;
		auto Advance = [this](const FString& Next)
		{
			++TrainingStep;
			TrainingPrompt = Next;
		};
		if (TrainingStep == 0 && Y > 400.f) Advance(TEXT("Accroupissez-vous (Ctrl / Rond) et passez sous la dalle."));
		else if (TrainingStep == 1 && Player->bIsCrouched && Y > 1000.f) Advance(TEXT("Sprintez (Maj / L3)."));
		else if (TrainingStep == 2 && Player->bSprinting && Y > 1500.f) Advance(TEXT("Couverture : C, contre le mur."));
		else if (TrainingStep == 3 && Player->bInCover) Advance(TEXT("Escalez la caisse (Espace / Croix)."));
		else if (TrainingStep == 4 && Player->GetActorLocation().Z > 160.f && Y > 2200.f) Advance(TEXT("Vision nocturne : N / pavé Haut."));
		else if (TrainingStep == 5 && Player->bNightVision) Advance(TEXT("Vision thermique : T / pavé Bas."));
		else if (TrainingStep == 6 && Player->bThermal)
		{
			Player->bThermal = false;
			Advance(TEXT("Tirez sur le projecteur."));
		}
		else if (TrainingStep == 7)
		{
			TArray<AMNShootableLight*> Lights;
			AMNShootableLight::GetAll(GetWorld(), Lights);
			for (AMNShootableLight* L : Lights)
			{
				if (L && L->LightId == TEXT("train") && !L->bLit)
				{
					Advance(TEXT("Trois frappes (V / R1) sur le mannequin, puis parade (Alt / L1)."));
				}
			}
		}
		else if (TrainingStep == 8)
		{
			TArray<AActor*> Guards;
			UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
			for (AActor* A : Guards)
			{
				if (AMNGuard* G = Cast<AMNGuard>(A))
				{
					if (G->bTrainingDummy && G->MeleeHits >= 3)
					{
						Advance(TEXT("Passez derrière lui et assommez-le (E / Carré)."));
					}
					if (G->bTrainingDummy && G->bDown && TrainingStep == 9)
					{
						Advance(TEXT("Rejoignez la sortie."));
					}
				}
			}
		}
		else if (TrainingStep == 9 && Y > 5200.f)
		{
			bTrainingDone = true;
			TrainingPrompt = TEXT("Entraînement terminé. Le Chai vous rend à l'équipe.");
			Mode->Say(TEXT("PHARE"), TEXT("Le Chai confirme. Tu es prêt pour Marseille."));
		}
	}
}

void AMNLevelDirector::FillSave(UMNSaveGame* Save) const
{
	if (!Save)
	{
		return;
	}
	Save->Level = LevelId;
	Save->TrainingStep = TrainingStep;
	TArray<AActor*> Lights;
	UGameplayStatics::GetAllActorsOfClass(this, AMNShootableLight::StaticClass(), Lights);
	for (AActor* A : Lights)
	{
		if (AMNShootableLight* L = Cast<AMNShootableLight>(A))
		{
			if (!L->bLit)
			{
				Save->LightsOff.Add(L->LightId);
			}
		}
	}
	TArray<AActor*> Guards;
	UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
	for (AActor* A : Guards)
	{
		if (AMNGuard* G = Cast<AMNGuard>(A))
		{
			if (G->bDown)
			{
				Save->GuardsDown.Add(G->GuardId);
				if (G->bDead)
				{
					Save->GuardsDead.Add(G->GuardId);
				}
			}
		}
	}
	TArray<AActor*> Hostages;
	UGameplayStatics::GetAllActorsOfClass(this, AMNHostage::StaticClass(), Hostages);
	for (AActor* A : Hostages)
	{
		if (AMNHostage* H = Cast<AMNHostage>(A))
		{
			Save->bHostageFreed = H->bFreed;
		}
	}
}

void AMNLevelDirector::ApplySave(UMNSaveGame* Save)
{
	if (!Save)
	{
		return;
	}
	TrainingStep = Save->TrainingStep;
	TArray<AActor*> Lights;
	UGameplayStatics::GetAllActorsOfClass(this, AMNShootableLight::StaticClass(), Lights);
	for (AActor* A : Lights)
	{
		if (AMNShootableLight* L = Cast<AMNShootableLight>(A))
		{
			if (Save->LightsOff.Contains(L->LightId))
			{
				L->SetLit(false);
			}
		}
	}
	TArray<AActor*> Guards;
	UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
	for (AActor* A : Guards)
	{
		if (AMNGuard* G = Cast<AMNGuard>(A))
		{
			if (Save->GuardsDown.Contains(G->GuardId))
			{
				G->SilenceDown(Save->GuardsDead.Contains(G->GuardId));
			}
		}
	}
	if (Save->bHostageFreed)
	{
		TArray<AActor*> Hostages;
		UGameplayStatics::GetAllActorsOfClass(this, AMNHostage::StaticClass(), Hostages);
		for (AActor* A : Hostages)
		{
			if (AMNHostage* H = Cast<AMNHostage>(A))
			{
				H->bFreed = true;
			}
		}
	}
}

void AMNLevelDirector::PrepareShot(FName ShotName)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ShotName == TEXT("Title") && TitleCamera)
		{
			PC->SetViewTarget(TitleCamera.Get());
			return;
		}
		if (APawn* Pawn = PC->GetPawn())
		{
			PC->SetViewTarget(Pawn);
		}
	}
	AMNCharacter* Player = Cast<AMNCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player)
	{
		return;
	}
	if (ShotName == TEXT("Docks"))
	{
		if (TitleCamera)
		{
			TitleCamera->SetActorLocation(FVector(1600.f, 400.f, 700.f));
			TitleCamera->SetActorRotation(FRotator(-8.f, 80.f, 0.f));
			if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
			{
				PC->SetViewTarget(TitleCamera.Get());
			}
		}
	}
	else if (ShotName == TEXT("Shadow"))
	{
		Player->SetActorLocation(FVector(400.f, 1600.f, 120.f));
		Player->Crouch();
	}
	else if (ShotName == TEXT("Night"))
	{
		Player->SetActorLocation(FVector(500.f, 1700.f, 120.f));
		Player->bNightVision = true;
		Player->bThermal = false;
	}
	else if (ShotName == TEXT("Takedown"))
	{
		Player->bNightVision = false;
		Player->SetActorLocation(FVector(620.f, 40.f, 120.f));
	}
	else if (ShotName == TEXT("Disguise"))
	{
		Player->bDisguised = true;
		Player->Suspicion = 0.35f;
		Player->SetActorLocation(FVector(900.f, 1600.f, 120.f));
		Player->UnCrouch();
	}
	else if (ShotName == TEXT("Hostage"))
	{
		Player->bDisguised = false;
		Player->bNightVision = false;
		Player->SetActorLocation(FVector(-1600.f, 3000.f, 120.f));
	}
}
