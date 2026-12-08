#include "MNLevelDirector.h"
#include "MNCharacter.h"
#include "MNGameInstance.h"
#include "MNGameMode.h"
#include "MNGuard.h"
#include "MNHostage.h"
#include "MNInteractPoint.h"
#include "MNSaveGame.h"
#include "MNShootableLight.h"
#include "MNMannequin.h"
#include "MeridienNoir.h"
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
#include "Engine/Light.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureCube.h"
#include "PhysicsEngine/BodySetup.h"
#include "EngineUtils.h"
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

void AMNLevelDirector::ApplyColor(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness, float Metallic, float UVScale, const TCHAR* Diffuse, const TCHAR* Normal, const TCHAR* RoughMap)
{
	if (!Comp)
	{
		return;
	}
	auto LoadTex = [](const TCHAR* Name) -> UTexture2D*
	{
		if (!Name)
		{
			return nullptr;
		}
		const FString Path = FString::Printf(TEXT("/Game/External/%s.%s"), Name, Name);
		return LoadObject<UTexture2D>(nullptr, *Path, nullptr, LOAD_NoWarn);
	};
	if (UMaterialInterface* GameMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Surface.M_Surface"), nullptr, LOAD_NoWarn))
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GameMat, Comp);
		MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
		MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		const FVector AbsScale = Comp->GetComponentScale().GetAbs();
		const float Longest = FMath::Max3(AbsScale.X, AbsScale.Y, AbsScale.Z);
		// Callers pass centimetres per tile. Basic shapes are 100 cm across UV 0-1, so repeats follow the actor scale.
		const float Repeats = FMath::Clamp((Longest * 100.f) / FMath::Max(UVScale, 1.f), 1.f, 32.f);
		MID->SetScalarParameterValue(TEXT("UVScale"), Repeats);
		if (UTexture2D* Tex = LoadTex(Diffuse))
		{
			MID->SetTextureParameterValue(TEXT("BaseColorTex"), Tex);
		}
		else if (Diffuse)
		{
			UE_LOG(LogMeridien, Warning, TEXT("Texture %s absente, le mesh reste teinté."), Diffuse);
		}
		if (UTexture2D* Tex = LoadTex(Normal))
		{
			MID->SetTextureParameterValue(TEXT("NormalTex"), Tex);
			MID->SetScalarParameterValue(TEXT("UseNormal"), 1.f);
		}
		if (UTexture2D* Tex = LoadTex(RoughMap))
		{
			MID->SetTextureParameterValue(TEXT("RoughnessTex"), Tex);
			MID->SetScalarParameterValue(TEXT("UseRoughTex"), 1.f);
		}
		static TSet<FName> Logged;
		const FName DiffuseName(Diffuse ? Diffuse : TEXT(""));
		if (Diffuse && !Logged.Contains(DiffuseName))
		{
			Logged.Add(DiffuseName);
			UE_LOG(LogMeridien, Display, TEXT("Texture %s : %s"), Diffuse, LoadTex(Diffuse) ? TEXT("ok") : TEXT("ABSENTE"));
		}
		const int32 Slots = FMath::Max(Comp->GetNumMaterials(), 1);
		for (int32 Slot = 0; Slot < Slots; ++Slot)
		{
			Comp->SetMaterial(Slot, MID);
		}
		if (Diffuse && FString(Diffuse).Contains(TEXT("Concrete034")))
		{
			static bool bLoggedWall = false;
			if (!bLoggedWall)
			{
				bLoggedWall = true;
				UE_LOG(LogMeridien, Display, TEXT("Mur : M_Surface + %s, UVScale %.1f repetitions (tuile %.0f cm, axe %.1f)."), Diffuse, Repeats, UVScale, Longest);
			}
		}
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

AActor* AMNLevelDirector::SpawnMesh(const FVector& Loc, const FVector& Scale, const FRotator& Rot, UStaticMesh* Mesh, const FLinearColor& Color, bool bBlock, float Roughness, float Metallic, float UVScale, const TCHAR* Diffuse, const TCHAR* Normal, const TCHAR* RoughMap)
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
	Actor->SetMobility(EComponentMobility::Movable);
	Actor->SetActorScale3D(Scale);
	if (UStaticMeshComponent* SMC = Actor->GetStaticMeshComponent())
	{
		SMC->SetMobility(EComponentMobility::Movable);
		SMC->SetStaticMesh(Mesh);
		if (!bBlock)
		{
			SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		ApplyColor(SMC, Color, Roughness, Metallic, UVScale, Diffuse, Normal, RoughMap);
	}
	Spawned.Add(Actor);
	return Actor;
}

struct FMNFabFit
{
	TArray<UStaticMesh*> Meshes;
	FBox Bounds = FBox(ForceInit);
	float Scale = 1.f;
	FVector ExtentCm = FVector::ZeroVector;
	bool bByHeight = false;
	bool bValid = false;
};

static float FabYaw(const FVector& ExtentCm, const FVector& WorldDir)
{
	const FVector LongAxis = (ExtentCm.X >= ExtentCm.Y) ? FVector(1.f, 0.f, 0.f) : FVector(0.f, 1.f, 0.f);
	const FVector Desired = WorldDir.GetSafeNormal2D();
	if (Desired.IsNearlyZero())
	{
		return 0.f;
	}
	return Desired.Rotation().Yaw - LongAxis.Rotation().Yaw;
}

bool AMNLevelDirector::LoadFab(const TCHAR* Folder, float TargetCm, bool bByHeight, FMNFabFit& Out)
{
	Out = FMNFabFit();
	Out.bByHeight = bByHeight;
	const FString Path = FString::Printf(TEXT("/Game/Fab/%s"), Folder);
	FAssetRegistryModule& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	TArray<FString> Scan;
	Scan.Add(Path);
	Assets.Get().ScanPathsSynchronous(Scan, true);
	TArray<FAssetData> Found;
	Assets.Get().GetAssetsByPath(*Path, Found, true);
	TArray<UStaticMesh*> All;
	for (const FAssetData& Data : Found)
	{
		if (UStaticMesh* Mesh = Cast<UStaticMesh>(Data.GetAsset()))
		{
			All.Add(Mesh);
		}
	}
	static TSet<FString> Logged;
	if (All.Num() == 0)
	{
		if (!Logged.Contains(Path))
		{
			Logged.Add(Path);
			UE_LOG(LogMeridien, Warning, TEXT("Fab %s ABSENT."), Folder);
		}
		return false;
	}

	UStaticMesh* Largest = nullptr;
	UStaticMesh* Second = nullptr;
	float LargestScore = -1.f;
	float SecondScore = -1.f;
	for (UStaticMesh* Mesh : All)
	{
		const float Score = Mesh->GetBoundingBox().GetSize().SizeSquared();
		if (Score > LargestScore)
		{
			Second = Largest;
			SecondScore = LargestScore;
			Largest = Mesh;
			LargestScore = Score;
		}
		else if (Score > SecondScore)
		{
			Second = Mesh;
			SecondScore = Score;
		}
	}

	bool bCatalog = false;
	if (Largest && Second && LargestScore > 0.f)
	{
		FBox Union(ForceInit);
		for (UStaticMesh* Mesh : All)
		{
			Union += Mesh->GetBoundingBox();
		}
		const float Spread = FVector::Dist(Largest->GetBoundingBox().GetCenter(), Second->GetBoundingBox().GetCenter());
		if (SecondScore > LargestScore * 0.45f && Spread > Union.GetSize().GetMax() * 0.25f)
		{
			bCatalog = true;
		}
	}

	if (bCatalog)
	{
		Out.Meshes.Add(Largest);
	}
	else
	{
		Out.Meshes = All;
	}
	for (UStaticMesh* Mesh : Out.Meshes)
	{
		Out.Bounds += Mesh->GetBoundingBox();
	}
	const FVector Size = Out.Bounds.GetSize();
	const float Axis = bByHeight ? Size.Z : FMath::Max(Size.X, Size.Y);
	if (Axis < KINDA_SMALL_NUMBER)
	{
		UE_LOG(LogMeridien, Warning, TEXT("Fab %s : bornes vides."), Folder);
		Out.Meshes.Reset();
		return false;
	}
	Out.Scale = TargetCm / Axis;
	Out.ExtentCm = Size * Out.Scale;
	Out.bValid = true;
	if (!Logged.Contains(Path))
	{
		Logged.Add(Path);
		UE_LOG(LogMeridien, Display, TEXT("Fab %s : %d meshes, axe %.1f cm, echelle %.4f."), Folder, Out.Meshes.Num(), Axis, Out.Scale);
	}
	return true;
}

AActor* AMNLevelDirector::SpawnFab(const FMNFabFit& Fit, const FVector& GroundCenter, const FRotator& Rot, bool bBlock)
{
	if (!Fit.bValid || Fit.Meshes.Num() == 0 || !GetWorld())
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(FVector::ZeroVector, Rot, Params);
	if (!Actor)
	{
		return nullptr;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Actor, TEXT("FabRoot"));
	Root->SetMobility(EComponentMobility::Movable);
	Actor->SetRootComponent(Root);
	Root->RegisterComponent();

	const FVector LocalAnchor(Fit.Bounds.GetCenter().X, Fit.Bounds.GetCenter().Y, Fit.Bounds.Min.Z);
	FVector Origin = GroundCenter - Rot.RotateVector(LocalAnchor * Fit.Scale);
	Origin.Z = GroundCenter.Z - Fit.Bounds.Min.Z * Fit.Scale;
	Actor->SetActorLocation(Origin);
	Actor->SetActorRotation(Rot);
	Actor->SetActorScale3D(FVector(Fit.Scale));

	for (UStaticMesh* Mesh : Fit.Meshes)
	{
		if (!Mesh)
		{
			continue;
		}
		UStaticMeshComponent* SMC = NewObject<UStaticMeshComponent>(Actor);
		SMC->SetMobility(EComponentMobility::Movable);
		if (UBodySetup* Body = Mesh->GetBodySetup())
		{
			Body->CollisionTraceFlag = CTF_UseComplexAsSimple;
		}
		SMC->SetStaticMesh(Mesh);
		SMC->SetupAttachment(Root);
		if (bBlock)
		{
			SMC->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			SMC->SetCollisionObjectType(ECC_WorldStatic);
			SMC->SetCollisionResponseToAllChannels(ECR_Block);
		}
		else
		{
			SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		SMC->RegisterComponent();
	}
	Spawned.Add(Actor);
	return Actor;
}

int32 AMNLevelDirector::TileFab(const FMNFabFit& Fit, const FVector& From, const FVector& To, const TCHAR* Label)
{
	if (!Fit.bValid)
	{
		return 0;
	}
	const float Length = FVector::Dist2D(From, To);
	const float Tile = FMath::Max(FMath::Max(Fit.ExtentCm.X, Fit.ExtentCm.Y), 50.f);
	if (Length < 10.f)
	{
		return 0;
	}
	const int32 Count = FMath::Max(1, FMath::RoundToInt(Length / Tile));
	const FVector Dir = (To - From).GetSafeNormal2D();
	const float Yaw = FabYaw(Fit.ExtentCm, Dir);
	const float Step = Length / Count;
	int32 Placed = 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Pos = From + Dir * (Step * (Index + 0.5f));
		if (SpawnFab(Fit, FVector(Pos.X, Pos.Y, From.Z), FRotator(0.f, Yaw, 0.f), true))
		{
			++Placed;
		}
	}
	if (Label)
	{
		UE_LOG(LogMeridien, Display, TEXT("Fab %s : %d segments."), Label, Placed);
	}
	return Placed;
}

void AMNLevelDirector::SpawnContainer(const FVector& Ground, float YawDeg, const FLinearColor& Tint, int32 Floors)
{
	FMNFabFit Fit;
	if (LoadFab(TEXT("freight_shipping_container_rusted_gltf"), 606.f, false, Fit))
	{
		const int32 Hash = FMath::Abs(FMath::RoundToInt(Ground.X) * 13 + FMath::RoundToInt(Ground.Y) * 7);
		const int32 Stack = 1 + (Hash % 2);
		const float Yaw = (Hash & 2) ? 180.f : 0.f;
		for (int32 Floor = 0; Floor < Stack; ++Floor)
		{
			SpawnFab(Fit, Ground + FVector(0.f, 0.f, Floor * Fit.ExtentCm.Z), FRotator(0.f, Yaw, 0.f), true);
		}
		UE_LOG(LogMeridien, Display, TEXT("Fab conteneur : pile %d, yaw %.0f."), Stack, Yaw);
		return;
	}
	UE_LOG(LogMeridien, Warning, TEXT("Fab conteneur ABSENT, cubes."));
	const float Length = 12.2f;
	const float Width = 2.44f;
	const float Height = 2.59f;
	const FRotator Yaw(0.f, YawDeg, 0.f);
	const FVector Forward = Yaw.Vector();
	for (int32 Floor = 0; Floor < Floors; ++Floor)
	{
		const FVector Loc = Ground + FVector(0.f, 0.f, (Floor + 0.5f) * Height * 100.f);
		SpawnMesh(Loc, FVector(Length, Width, Height), Yaw, CubeMesh(), Tint, true, 0.5f, 0.45f, 220.f,
			TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
		const FVector Door = Loc + Forward * (Length * 50.f - 6.f);
		SpawnMesh(Door, FVector(0.08f, Width * 0.9f, Height * 0.86f), Yaw, CubeMesh(), Tint * 0.45f, false, 0.55f, 0.35f, 200.f,
			TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
	}
}

void AMNLevelDirector::SpawnFacadeDoors(const FVector& Center, const FVector& Scale)
{
	const bool bAlongY = Scale.Y >= Scale.X;
	const float Length = (bAlongY ? Scale.Y : Scale.X) * 100.f;
	const float Thick = (bAlongY ? Scale.X : Scale.Y) * 100.f;
	const float Height = Scale.Z * 100.f;
	const FVector Along = bAlongY ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f);
	const FVector Out = bAlongY ? FVector(1.f, 0.f, 0.f) : FVector(0.f, 1.f, 0.f);
	const float Bottom = Center.Z - Height * 0.5f;
	const float Face = Thick * 0.5f;
	FMNFabFit Door;
	const bool bDoor = LoadFab(TEXT("door_pack_free_gltf"), 210.f, true, Door);
	int32 Placed = 0;
	for (float Sign : {1.f, -1.f})
	{
		const FVector Side = Out * Sign;
		FVector At = Center - Along * (Length * 0.22f) + Side * (Face + 12.f);
		At.Z = Bottom;
		if (bDoor && SpawnFab(Door, At, FRotator(0.f, FabYaw(Door.ExtentCm, Along), 0.f), true))
		{
			++Placed;
			continue;
		}
		At.Z = Bottom + 140.f;
		const FVector DoorScale = bAlongY ? FVector(0.45f, 1.6f, 2.7f) : FVector(1.6f, 0.45f, 2.7f);
		SpawnMesh(At, DoorScale, FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.1f, 0.06f, 0.035f), false, 0.45f, 0.1f, 140.f,
			TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
		const FVector Lintel = bAlongY ? FVector(0.4f, 2.1f, 0.28f) : FVector(2.1f, 0.4f, 0.28f);
		const FLinearColor Stone(0.42f, 0.4f, 0.36f);
		SpawnMesh(At + FVector(0.f, 0.f, 155.f) + Side * 10.f, Lintel, FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.65f, 0.f, 160.f,
			TEXT("Concrete034_1K_Color"), TEXT("Concrete034_1K_NormalGL"), TEXT("Concrete034_1K_Roughness"));
	}
	if (Placed > 0)
	{
		UE_LOG(LogMeridien, Display, TEXT("Fab porte : %d."), Placed);
	}
	else
	{
		UE_LOG(LogMeridien, Warning, TEXT("Fab porte ABSENTE, cube."));
	}
}

void AMNLevelDirector::DressFacade(const FVector& Center, const FVector& Scale)
{
	const bool bAlongY = Scale.Y >= Scale.X;
	const float Length = (bAlongY ? Scale.Y : Scale.X) * 100.f;
	const float Thick = (bAlongY ? Scale.X : Scale.Y) * 100.f;
	const float Height = Scale.Z * 100.f;
	const FVector Along = bAlongY ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f);
	const FVector Out = bAlongY ? FVector(1.f, 0.f, 0.f) : FVector(0.f, 1.f, 0.f);
	const float Bottom = Center.Z - Height * 0.5f;
	const float Face = Thick * 0.5f;
	const TCHAR* WallD = TEXT("Concrete034_1K_Color");
	const TCHAR* WallN = TEXT("Concrete034_1K_NormalGL");
	const TCHAR* WallR = TEXT("Concrete034_1K_Roughness");
	const FLinearColor Stone(0.42f, 0.4f, 0.36f);
	const FLinearColor Trim(0.22f, 0.2f, 0.18f);
	int32 Plinths = 0;
	int32 Piers = 0;
	int32 Windows = 0;
	int32 Doors = 0;

	FVector PlinthScale = Scale;
	PlinthScale.Z = 0.7f;
	if (bAlongY) PlinthScale.X += 1.1f; else PlinthScale.Y += 1.1f;
	SpawnMesh(FVector(Center.X, Center.Y, Bottom + 35.f), PlinthScale, FRotator::ZeroRotator, CubeMesh(), Trim, false, 0.92f, 0.f, 200.f, WallD, WallN, WallR);
	++Plinths;

	FVector Cornice = Scale;
	Cornice.Z = 0.45f;
	if (bAlongY) Cornice.X += 1.2f; else Cornice.Y += 1.2f;
	SpawnMesh(FVector(Center.X, Center.Y, Bottom + Height + 22.f), Cornice, FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.6f, 0.f, 200.f, WallD, WallN, WallR);
	++Plinths;

	const int32 Bays = FMath::Max(1, FMath::FloorToInt(Length / 450.f));
	for (float Sign : {1.f, -1.f})
	{
		const FVector Side = Out * Sign;
		for (int32 Index = 0; Index <= Bays; ++Index)
		{
			const float AlongOffset = (Index / static_cast<float>(Bays) - 0.5f) * (Length - 40.f);
			FVector Pier = Center + Along * AlongOffset + Side * (Face + 40.f);
			Pier.Z = Center.Z;
			const FVector PierScale = bAlongY ? FVector(0.85f, 0.55f, Scale.Z * 0.98f) : FVector(0.55f, 0.85f, Scale.Z * 0.98f);
			SpawnMesh(Pier, PierScale, FRotator::ZeroRotator, CubeMesh(), Trim, false, 0.9f, 0.f, 180.f, WallD, WallN, WallR);
			++Piers;
		}

		const int32 WindowCount = FMath::Clamp(Bays, 1, 6);
		for (int32 Index = 0; Index < WindowCount; ++Index)
		{
			const float AlongOffset = ((Index + 0.5f) / WindowCount - 0.5f) * Length * 0.84f;
			const FVector FacePoint = Center + Along * AlongOffset + Side * Face;
			FVector Hole = FacePoint - Side * 8.f;
			Hole.Z = Bottom + Height * 0.62f;
			const FVector HoleScale = bAlongY ? FVector(0.4f, 1.2f, 1.55f) : FVector(1.2f, 0.4f, 1.55f);
			AActor* Window = SpawnMesh(Hole, HoleScale, FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.012f, 0.01f, 0.008f), false, 0.15f, 0.f, 80.f, nullptr, nullptr, nullptr);
			if (AStaticMeshActor* SM = Cast<AStaticMeshActor>(Window))
			{
				if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(SM->GetStaticMeshComponent()->GetMaterial(0)))
				{
					MID->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(0.7f, 0.32f, 0.1f));
				}
			}
			++Windows;
			const FVector FrameH = bAlongY ? FVector(0.35f, 1.7f, 0.22f) : FVector(1.7f, 0.35f, 0.22f);
			const FVector FrameV = bAlongY ? FVector(0.35f, 0.22f, 1.95f) : FVector(0.22f, 0.35f, 1.95f);
			const FVector FramePos = FacePoint + Side * 28.f;
			SpawnMesh(FramePos + FVector(0.f, 0.f, 90.f), FrameH, FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.7f, 0.f, 140.f, WallD, WallN, WallR);
			SpawnMesh(FramePos + FVector(0.f, 0.f, -90.f), FrameH, FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.7f, 0.f, 140.f, WallD, WallN, WallR);
			SpawnMesh(FramePos + Along * 72.f, FrameV, FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.7f, 0.f, 140.f, WallD, WallN, WallR);
			SpawnMesh(FramePos - Along * 72.f, FrameV, FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.7f, 0.f, 140.f, WallD, WallN, WallR);
		}

	}
	SpawnFacadeDoors(Center, Scale);
	Doors = 2;

	UE_LOG(LogMeridien, Display, TEXT("Facade %s : plinthes %d, pilastres %d, fenetres %d, portes %d (deux faces)."),
		*Center.ToCompactString(), Plinths, Piers, Windows, Doors);
}

UStaticMesh* AMNLevelDirector::LoadPropMesh(const TCHAR* Id)
{
	const FString Needle(Id);
	const FString Direct = FString::Printf(TEXT("/Game/External/Models/%s.%s"), Id, Id);
	if (UStaticMesh* DirectMesh = LoadObject<UStaticMesh>(nullptr, *Direct, nullptr, LOAD_NoWarn))
	{
		return DirectMesh;
	}
	FAssetRegistryModule& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	TArray<FString> Scan;
	Scan.Add(TEXT("/Game/External/Models"));
	Assets.Get().ScanPathsSynchronous(Scan, true);
	TArray<FAssetData> Found;
	Assets.Get().GetAssetsByPath(TEXT("/Game/External/Models"), Found, true);
	for (const FAssetData& Data : Found)
	{
		if (!Data.AssetName.ToString().Contains(Needle))
		{
			continue;
		}
		if (UStaticMesh* Mesh = Cast<UStaticMesh>(Data.GetAsset()))
		{
			return Mesh;
		}
	}
	return nullptr;
}

bool AMNLevelDirector::SpawnProp(const TCHAR* Id, const FVector& Loc, const FRotator& Rot, float ExtraScale)
{
	UStaticMesh* Mesh = LoadPropMesh(Id);
	if (!Mesh)
	{
		UE_LOG(LogMeridien, Warning, TEXT("Prop %s ABSENT."), Id);
		return false;
	}
	const FBox Box = Mesh->GetBoundingBox();
	const float MaxDim = (Box.Max - Box.Min).GetAbsMax();
	const float Unit = (MaxDim > 1.f && MaxDim < 25.f) ? 100.f : 1.f;
	const float Lift = -Box.Min.Z * Unit * ExtraScale;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Loc + FVector(0.f, 0.f, Lift), Rot, Params);
	if (!Actor)
	{
		return false;
	}
	Actor->SetMobility(EComponentMobility::Movable);
	Actor->SetActorScale3D(FVector(Unit * ExtraScale));
	if (UStaticMeshComponent* SMC = Actor->GetStaticMeshComponent())
	{
		SMC->SetMobility(EComponentMobility::Movable);
		SMC->SetStaticMesh(Mesh);
		SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (FString(Id).Contains(TEXT("Barrel")))
		{
			static int32 BarrelIndex = 0;
			const bool bBlue = (BarrelIndex++ % 2) == 0;
			const FLinearColor Paint = bBlue ? FLinearColor(0.12f, 0.18f, 0.38f) : FLinearColor(0.42f, 0.08f, 0.06f);
			ApplyColor(SMC, Paint, 0.42f, 0.55f, 70.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
		}
	}
	Spawned.Add(Actor);
	UE_LOG(LogMeridien, Display, TEXT("Prop %s place (taille %.0f, echelle %.2f)."), Id, MaxDim, Unit * ExtraScale);
	return true;
}

void AMNLevelDirector::SetShotKey(const FVector& Loc, float Intensity, const FLinearColor& Color)
{
	if (!ShotKey)
	{
		return;
	}
	ShotKey->SetActorLocation(Loc);
	if (UPointLightComponent* Light = Cast<UPointLightComponent>(ShotKey->GetLightComponent()))
	{
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensity(Intensity);
		Light->SetAttenuationRadius(Intensity > 1.f ? 2800.f : 100.f);
		Light->SetLightColor(Color);
		Light->SetCastShadows(false);
		Light->SetVisibility(Intensity > 1.f);
	}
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
	Lamp->UseStreetLampMesh(LoadPropMesh(TEXT("street_lamp_01")));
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
	Guard->ApplyLook();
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

void AMNLevelDirector::StripDefaultLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	TArray<AActor*> Kill;
	auto IsOurs = [this](const AActor* Actor)
	{
		for (const TObjectPtr<AActor>& Item : Spawned)
		{
			if (Item.Get() == Actor)
			{
				return true;
			}
		}
		return false;
	};
	auto Collect = [&](UClass* Cls)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(World, Cls, Found);
		for (AActor* Actor : Found)
		{
			if (Actor && !IsOurs(Actor))
			{
				Kill.AddUnique(Actor);
			}
		}
	};
	Collect(ADirectionalLight::StaticClass());
	Collect(ASkyLight::StaticClass());
	Collect(APointLight::StaticClass());
	Collect(ASpotLight::StaticClass());
	Collect(AExponentialHeightFog::StaticClass());
	Collect(APostProcessVolume::StaticClass());
	Collect(ASkyAtmosphere::StaticClass());
	Collect(AStaticMeshActor::StaticClass());
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		const FString ClassName = It->GetClass()->GetName();
		if (ClassName.Contains(TEXT("SkySphere")) || ClassName.Contains(TEXT("VolumetricCloud")))
		{
			if (!IsOurs(*It))
			{
				Kill.AddUnique(*It);
			}
		}
	}
	for (AActor* Actor : Kill)
	{
		Actor->Destroy();
	}
	UE_LOG(LogMeridien, Display, TEXT("Eclairage de la carte Entry retiré : %d acteurs."), Kill.Num());
}

void AMNLevelDirector::SpawnSky()
{
	StripDefaultLighting();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASkyAtmosphere* Atmo = GetWorld()->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Atmo)
	{
		Spawned.Add(Atmo);
	}

	ADirectionalLight* Moon = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0, 0, 800), FRotator(12.f, -40.f, 0.f), Params);
	if (Moon)
	{
		Moon->SetMobility(EComponentMobility::Movable);
		if (UDirectionalLightComponent* Dir = Cast<UDirectionalLightComponent>(Moon->GetLightComponent()))
		{
			Dir->SetMobility(EComponentMobility::Movable);
			Dir->SetIntensity(1.6f);
			Dir->SetLightColor(FLinearColor(0.62f, 0.74f, 1.f));
			Dir->SetCastShadows(true);
			Dir->SetAtmosphereSunLight(true);
			Dir->AtmosphereSunLightIndex = 0;
		}
		Spawned.Add(Moon);
	}

	ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Sky && Sky->GetLightComponent())
	{
		USkyLightComponent* SkyComp = Sky->GetLightComponent();
		SkyComp->SetMobility(EComponentMobility::Movable);
		SkyComp->SetLowerHemisphereColor(FLinearColor(0.015f, 0.02f, 0.035f));
		SkyComp->bLowerHemisphereIsBlack = false;
		SkyComp->SetRealTimeCapture(false);
		UTextureCube* NightHDR = LoadObject<UTextureCube>(nullptr, TEXT("/Game/External/dikhololo_night_1k.dikhololo_night_1k"));
		if (NightHDR)
		{
			SkyComp->SetCubemap(NightHDR);
			SkyComp->SourceType = SLS_SpecifiedCubemap;
			SkyComp->SetIntensity(2.4f);
			UE_LOG(LogMeridien, Display, TEXT("SkyLight : cubemap %s"), *NightHDR->GetPathName());
		}
		else
		{
			SkyComp->SetIntensity(1.5f);
			SkyComp->SetLightColor(FLinearColor(0.18f, 0.24f, 0.4f));
			SkyComp->RecaptureSky();
			UE_LOG(LogMeridien, Display, TEXT("SkyLight : pas de HDRI, recapture du ciel nocturne."));
		}
		Spawned.Add(Sky);
	}

	AExponentialHeightFog* FogActor = GetWorld()->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (FogActor)
	{
		UExponentialHeightFogComponent* Fog = FogActor->GetComponent();
		Fog->SetMobility(EComponentMobility::Movable);
		Fog->SetFogDensity(0.005f);
		Fog->SetFogHeightFalloff(0.22f);
		Fog->SetFogInscatteringColor(FLinearColor(0.05f, 0.06f, 0.09f));
		Fog->SetVolumetricFog(true);
		Fog->VolumetricFogDistance = 3500.f;
		Fog->VolumetricFogExtinctionScale = 0.22f;
		Spawned.Add(FogActor);
	}

	APostProcessVolume* PP = GetWorld()->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (PP)
	{
		PP->bUnbound = true;
		PP->Settings.bOverride_AutoExposureMethod = true;
		PP->Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
		PP->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		PP->Settings.AutoExposureApplyPhysicalCameraExposure = true;
		PP->Settings.bOverride_AutoExposureBias = true;
		PP->Settings.AutoExposureBias = 1.f;
		PP->Settings.bOverride_AutoExposureMinBrightness = true;
		PP->Settings.AutoExposureMinBrightness = 0.f;
		PP->Settings.bOverride_AutoExposureMaxBrightness = true;
		PP->Settings.AutoExposureMaxBrightness = 2.f;
		PP->Settings.bOverride_AutoExposureSpeedUp = true;
		PP->Settings.AutoExposureSpeedUp = 4.f;
		PP->Settings.bOverride_AutoExposureSpeedDown = true;
		PP->Settings.AutoExposureSpeedDown = 2.f;
		PP->Settings.bOverride_BloomIntensity = true;
		PP->Settings.BloomIntensity = 0.35f;
		PP->Settings.bOverride_BloomThreshold = true;
		PP->Settings.BloomThreshold = 0.85f;
		PP->Settings.bOverride_VignetteIntensity = true;
		PP->Settings.VignetteIntensity = 0.32f;
		Spawned.Add(PP);
	}

	ShotKey = GetWorld()->SpawnActor<APointLight>(FVector(0.f, 0.f, 400.f), FRotator::ZeroRotator, Params);
	if (ShotKey)
	{
		ShotKey->SetMobility(EComponentMobility::Movable);
		SetShotKey(FVector::ZeroVector, 0.f, FLinearColor::White);
		Spawned.Add(ShotKey);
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
	ShotKey = nullptr;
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

	const FLinearColor Concrete(0.58f, 0.56f, 0.52f);
	const FLinearColor Steel(0.85f, 0.8f, 0.72f);
	const FLinearColor Red(0.92f, 0.78f, 0.68f);
	const FLinearColor Blue(0.72f, 0.8f, 0.9f);
	const FLinearColor Green(0.75f, 0.86f, 0.72f);
	const TCHAR* WallD = TEXT("Concrete034_1K_Color");
	const TCHAR* WallN = TEXT("Concrete034_1K_NormalGL");
	const TCHAR* WallR = TEXT("Concrete034_1K_Roughness");
	const bool bAsphalt = LoadObject<UTexture2D>(nullptr, TEXT("/Game/External/asphalt_02_diff_1k.asphalt_02_diff_1k"), nullptr, LOAD_NoWarn) != nullptr;
	const TCHAR* QuayD = bAsphalt ? TEXT("asphalt_02_diff_1k") : TEXT("concrete_floor_worn_001_diff_1k");
	const TCHAR* QuayN = bAsphalt ? TEXT("asphalt_02_nor_gl_1k") : TEXT("concrete_floor_worn_001_nor_gl_1k");
	const TCHAR* QuayR = bAsphalt ? TEXT("asphalt_02_rough_1k") : TEXT("concrete_floor_worn_001_rough_1k");

	SpawnMesh(FVector(0.f, 1800.f, -20.f), FVector(90.f, 70.f, 0.4f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.32f, 0.32f, 0.33f), true, 0.78f, 0.f, 200.f, QuayD, QuayN, QuayR);
	UE_LOG(LogMeridien, Display, TEXT("Sol : %s (asphalte %s), tuile 200 cm sur l'echelle de l'acteur, teinte sombre pour eviter le blanc crame."),
		QuayD, bAsphalt ? TEXT("oui") : TEXT("non, repli concrete_floor_worn"));
	FMNFabFit ConcreteWall;
	const bool bConcreteWall = LoadFab(TEXT("dirty_leaking_concrete_wall_gltf"), 300.f, true, ConcreteWall);
	if (bConcreteWall)
	{
		TileFab(ConcreteWall, FVector(-4400.f, 5200.f, 0.f), FVector(4400.f, 5200.f, 0.f), TEXT("mur quai"));
		TileFab(ConcreteWall, FVector(2100.f, 3400.f, 0.f), FVector(2100.f, 5200.f, 0.f), TEXT("mur quai retour"));
	}
	else
	{
		UE_LOG(LogMeridien, Warning, TEXT("Fab mur beton ABSENT, cubes."));
		SpawnMesh(FVector(0.f, 5200.f, 22.f), FVector(88.f, 0.55f, 0.4f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.75f, 0.f, 160.f, WallD, WallN, WallR);
		SpawnMesh(FVector(2100.f, 4300.f, 18.f), FVector(0.5f, 18.f, 0.35f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.75f, 0.f, 160.f, WallD, WallN, WallR);
	}
	const FVector Puddles[] = {
		FVector(-400.f, 600.f, 4.f), FVector(900.f, 1400.f, 4.f), FVector(300.f, 2400.f, 4.f),
		FVector(-1200.f, 1800.f, 4.f), FVector(1600.f, 2800.f, 4.f), FVector(400.f, 3600.f, 4.f)
	};
	for (const FVector& Puddle : Puddles)
	{
		SpawnMesh(Puddle, FVector(2.4f, 1.6f, 0.02f), FRotator(0.f, 15.f, 0.f), CubeMesh(), FLinearColor(0.02f, 0.025f, 0.03f), false, 0.04f, 0.02f, 120.f, QuayD, nullptr, nullptr);
	}
	SpawnMesh(FVector(0.f, 7200.f, -40.f), FVector(120.f, 40.f, 0.15f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.012f, 0.02f, 0.03f), false, 0.04f, 0.08f, 14.f, nullptr, nullptr, nullptr);

	if (bConcreteWall)
	{
		TileFab(ConcreteWall, FVector(-220.f, -600.f, 0.f), FVector(-220.f, 200.f, 0.f), TEXT("mur fond"));
		SpawnFacadeDoors(FVector(-220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f));
		TileFab(ConcreteWall, FVector(220.f, -600.f, 0.f), FVector(220.f, 200.f, 0.f), TEXT("mur fond"));
		SpawnFacadeDoors(FVector(220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f));
		TileFab(ConcreteWall, FVector(-220.f, -620.f, 0.f), FVector(220.f, -620.f, 0.f), TEXT("mur fond"));
		SpawnFacadeDoors(FVector(0.f, -620.f, 160.f), FVector(4.4f, 0.4f, 3.2f));
	}
	else
	{
		SpawnMesh(FVector(-220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
		DressFacade(FVector(-220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f));
		SpawnMesh(FVector(220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
		DressFacade(FVector(220.f, -200.f, 160.f), FVector(0.4f, 8.f, 3.2f));
		SpawnMesh(FVector(0.f, -620.f, 160.f), FVector(4.4f, 0.4f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
		DressFacade(FVector(0.f, -620.f, 160.f), FVector(4.4f, 0.4f, 3.2f));
	}

	FMNFabFit FenceMesh;
	if (LoadFab(TEXT("chain_link_fence_gltf"), 220.f, true, FenceMesh))
	{
		TileFab(FenceMesh, FVector(-2500.f, 200.f, 0.f), FVector(-700.f, 200.f, 0.f), TEXT("cloture"));
		TileFab(FenceMesh, FVector(-100.f, 200.f, 0.f), FVector(500.f, 200.f, 0.f), TEXT("cloture"));
		TileFab(FenceMesh, FVector(900.f, 200.f, 0.f), FVector(1900.f, 200.f, 0.f), TEXT("cloture"));
		TileFab(FenceMesh, FVector(-2500.f, 200.f, 0.f), FVector(-2500.f, 2400.f, 0.f), TEXT("cloture"));
		TileFab(FenceMesh, FVector(2000.f, 200.f, 0.f), FVector(2000.f, 3800.f, 0.f), TEXT("cloture"));
		TileFab(FenceMesh, FVector(-1000.f, 3200.f, 0.f), FVector(1900.f, 3200.f, 0.f), TEXT("cloture"));
	}
	else
	{
		UE_LOG(LogMeridien, Warning, TEXT("Fab cloture ABSENTE, cubes."));
		SpawnMesh(FVector(-1600.f, 200.f, 120.f), FVector(18.f, 0.2f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true, 0.45f, 0.7f, 8.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
		SpawnMesh(FVector(200.f, 200.f, 120.f), FVector(6.f, 0.2f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true, 0.45f, 0.7f, 6.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
		SpawnMesh(FVector(1400.f, 200.f, 120.f), FVector(10.f, 0.2f, 2.4f), FRotator::ZeroRotator, CubeMesh(), Steel, true, 0.45f, 0.7f, 6.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
		for (int32 Fence = 0; Fence < 8; ++Fence)
		{
			SpawnProp(TEXT("modular_chainlink_fence"), FVector(-2400.f + Fence * 280.f, 210.f, 0.f), FRotator(0.f, 90.f, 0.f));
		}
	}

	SpawnContainer(FVector(-200.f, 1500.f, 0.f), 90.f, Red, 2);
	SpawnContainer(FVector(-200.f, 2100.f, 0.f), 90.f, Blue, 2);
	SpawnContainer(FVector(250.f, 2700.f, 0.f), 90.f, Green, 2);
	SpawnContainer(FVector(200.f, 2300.f, 0.f), 0.f, Red, 2);

	const TCHAR* Crates[] = { TEXT("wooden_crate_01"), TEXT("old_military_crate") };
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const float X = -600.f + (Index % 4) * 420.f;
		const float Y = 500.f + (Index / 4) * 900.f;
		if (!SpawnProp(Crates[Index % 2], FVector(X, Y, 0.f), FRotator(0.f, Index * 17.f, 0.f)))
		{
			SpawnMesh(FVector(X, Y, 50.f), FVector(1.15f, 0.8f, 1.f), FRotator(0.f, Index * 17.f, 0.f), CubeMesh(), FLinearColor(0.45f, 0.32f, 0.18f), true, 0.75f, 0.f, 200.f, nullptr, nullptr, nullptr);
		}
	}
	for (int32 Index = 0; Index < 6; ++Index)
	{
		SpawnProp(TEXT("Barrel_01"), FVector(1100.f + (Index % 3) * 90.f, 300.f + (Index / 3) * 700.f, 0.f), FRotator(0.f, Index * 30.f, 0.f));
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		SpawnProp(TEXT("lifebuoy"), FVector(1700.f, 600.f + Index * 700.f, 130.f), FRotator(90.f, 180.f, 0.f));
		SpawnProp(TEXT("concrete_road_barrier"), FVector(-1400.f + Index * 500.f, 80.f, 0.f), FRotator(0.f, 90.f, 0.f));
	}
	SpawnProp(TEXT("hanging_industrial_lamp"), FVector(1600.f, 1600.f, 420.f), FRotator::ZeroRotator);
	SpawnProp(TEXT("hanging_industrial_lamp"), FVector(-1750.f, 2050.f, 320.f), FRotator::ZeroRotator);
	SpawnProp(TEXT("street_lamp_01"), FVector(460.f, 640.f, 0.f), FRotator::ZeroRotator);
	SpawnProp(TEXT("street_lamp_01"), FVector(1500.f, 2100.f, 0.f), FRotator(0.f, 180.f, 0.f));

	SpawnMesh(FVector(2400.f, 1600.f, 700.f), FVector(0.45f, 0.45f, 14.f), FRotator::ZeroRotator, CubeMesh(), Steel, true, 0.4f, 0.75f, 250.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
	SpawnMesh(FVector(1700.f, 1600.f, 1380.f), FVector(14.f, 0.4f, 0.35f), FRotator::ZeroRotator, CubeMesh(), Steel, false, 0.4f, 0.75f, 250.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), TEXT("rusty_metal_02_rough_1k"));
	const FLinearColor Hull(0.22f, 0.2f, 0.18f);
	SpawnMesh(FVector(900.f, 4550.f, 55.f), FVector(2.4f, 1.7f, 0.7f), FRotator(0.f, 6.f, 0.f), CubeMesh(), Hull, true, 0.5f, 0.1f, 180.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), nullptr);
	SpawnMesh(FVector(1300.f, 4520.f, 48.f), FVector(4.6f, 1.25f, 0.55f), FRotator(0.f, 6.f, 0.f), CubeMesh(), Hull, true, 0.5f, 0.1f, 180.f, TEXT("rusty_metal_02_diff_1k"), TEXT("rusty_metal_02_nor_gl_1k"), nullptr);
	SpawnMesh(FVector(1750.f, 4490.f, 40.f), FVector(2.2f, 0.55f, 0.32f), FRotator(0.f, 6.f, 0.f), CubeMesh(), Hull * 0.8f, true, 0.5f, 0.1f, 180.f, TEXT("rusty_metal_02_diff_1k"), nullptr, nullptr);
	SpawnMesh(FVector(1180.f, 4520.f, 115.f), FVector(1.5f, 1.05f, 0.7f), FRotator(0.f, 6.f, 0.f), CubeMesh(), FLinearColor(0.35f, 0.32f, 0.28f), true, 0.7f, 0.f, 200.f, nullptr, nullptr, nullptr);

	FMNFabFit Entrance;
	if (LoadFab(TEXT("entrance_to_abandoned_machine_factory_swiderski_gltf"), 1000.f, false, Entrance))
	{
		const float Yaw = FabYaw(Entrance.ExtentCm, FVector(1.f, 0.f, 0.f));
		SpawnFab(Entrance, FVector(-1800.f, 2500.f, 0.f), FRotator(0.f, Yaw, 0.f), true);
		UE_LOG(LogMeridien, Display, TEXT("Fab entree usine : placee, yaw %.0f."), Yaw);
	}
	else
	{
		UE_LOG(LogMeridien, Warning, TEXT("Fab entree usine ABSENTE, facade cubes."));
		SpawnMesh(FVector(-1800.f, 2500.f, 160.f), FVector(12.f, 0.3f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
		DressFacade(FVector(-1800.f, 2500.f, 160.f), FVector(12.f, 0.3f, 3.2f));
	}
	if (bConcreteWall)
	{
		TileFab(ConcreteWall, FVector(-2400.f, 3400.f, 0.f), FVector(-1200.f, 3400.f, 0.f), TEXT("mur fond"));
		TileFab(ConcreteWall, FVector(-2400.f, 2500.f, 0.f), FVector(-2400.f, 3400.f, 0.f), TEXT("mur fond"));
	}
	else
	{
		SpawnMesh(FVector(-1800.f, 3400.f, 160.f), FVector(12.f, 0.3f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
		DressFacade(FVector(-1800.f, 3400.f, 160.f), FVector(12.f, 0.3f, 3.2f));
		SpawnMesh(FVector(-2400.f, 2950.f, 160.f), FVector(0.3f, 9.f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
		DressFacade(FVector(-2400.f, 2950.f, 160.f), FVector(0.3f, 9.f, 3.2f));
	}
	SpawnMesh(FVector(-1200.f, 2300.f, 160.f), FVector(0.3f, 3.5f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
	DressFacade(FVector(-1200.f, 2300.f, 160.f), FVector(0.3f, 3.5f, 3.2f));
	SpawnMesh(FVector(-1200.f, 3300.f, 160.f), FVector(0.3f, 2.2f, 3.2f), FRotator::ZeroRotator, CubeMesh(), Concrete, true, 0.82f, 0.f, 250.f, WallD, WallN, WallR);
	DressFacade(FVector(-1200.f, 3300.f, 160.f), FVector(0.3f, 2.2f, 3.2f));
	SpawnMesh(FVector(-1800.f, 2950.f, 340.f), FVector(11.2f, 8.2f, 0.22f), FRotator::ZeroRotator, CubeMesh(), Concrete * 0.75f, true, 0.9f, 0.f, 200.f, WallD, WallN, WallR);
	SpawnMesh(FVector(-1800.f, 2520.f, 480.f), FVector(12.2f, 0.55f, 2.4f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.28f, 0.26f, 0.24f), false, 0.8f, 0.f, 180.f, WallD, WallN, WallR);
	SpawnMesh(FVector(-1800.f, 3380.f, 480.f), FVector(12.2f, 0.55f, 2.4f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.28f, 0.26f, 0.24f), false, 0.8f, 0.f, 180.f, WallD, WallN, WallR);
	SpawnMesh(FVector(-2380.f, 2950.f, 480.f), FVector(0.55f, 8.6f, 2.4f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.28f, 0.26f, 0.24f), false, 0.8f, 0.f, 180.f, WallD, WallN, WallR);
	SpawnMesh(FVector(-1220.f, 2950.f, 480.f), FVector(0.55f, 8.6f, 2.4f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.28f, 0.26f, 0.24f), false, 0.8f, 0.f, 180.f, WallD, WallN, WallR);
	SpawnMesh(FVector(-1800.f, 2950.f, 560.f), FVector(4.5f, 3.2f, 1.6f), FRotator::ZeroRotator, CubeMesh(), Concrete * 0.7f, false, 0.75f, 0.f, 160.f, WallD, WallN, WallR);
	SpawnMesh(FVector(-1900.f, 2200.f, 45.f), FVector(1.6f, 0.8f, 0.8f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.4f, 0.28f, 0.16f), true, 0.7f, 0.f, 2.f, nullptr, nullptr, nullptr);
	APointLight* OfficeFill = GetWorld()->SpawnActor<APointLight>(FVector(-1800.f, 2900.f, 220.f), FRotator::ZeroRotator);
	if (OfficeFill)
	{
		OfficeFill->SetMobility(EComponentMobility::Movable);
		if (UPointLightComponent* Fill = Cast<UPointLightComponent>(OfficeFill->GetLightComponent()))
		{
			Fill->SetMobility(EComponentMobility::Movable);
			Fill->SetIntensity(8000.f);
			Fill->SetAttenuationRadius(900.f);
			Fill->SetLightColor(FLinearColor(1.f, 0.82f, 0.6f));
			Fill->SetCastShadows(false);
		}
		Spawned.Add(OfficeFill);
	}

	const FLinearColor Stone(0.62f, 0.58f, 0.52f);
	SpawnMesh(FVector(400.f, 7600.f, 40.f), FVector(36.f, 20.f, 0.8f), FRotator::ZeroRotator, CubeMesh(), Concrete * 0.7f, false, 0.9f, 0.f, 400.f, WallD, WallN, WallR);
	SpawnMesh(FVector(400.f, 8200.f, 140.f), FVector(22.f, 14.f, 1.6f), FRotator::ZeroRotator, CubeMesh(), Concrete * 0.75f, false, 0.9f, 0.f, 350.f, WallD, WallN, WallR);
	SpawnMesh(FVector(400.f, 8600.f, 380.f), FVector(7.f, 18.f, 3.6f), FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.75f, 0.f, 220.f, WallD, WallN, WallR);
	SpawnMesh(FVector(400.f, 9100.f, 620.f), FVector(3.4f, 3.4f, 7.5f), FRotator::ZeroRotator, CubeMesh(), Stone, false, 0.7f, 0.f, 180.f, WallD, WallN, WallR);
	SpawnMesh(FVector(400.f, 9100.f, 1080.f), FVector(2.2f, 2.2f, 1.4f), FRotator::ZeroRotator, SphereMesh(), Stone, false, 0.6f, 0.f, 150.f, nullptr, nullptr, nullptr);
	SpawnMesh(FVector(400.f, 9100.f, 1220.f), FVector(0.28f, 0.28f, 2.4f), FRotator::ZeroRotator, CubeMesh(), FLinearColor(0.85f, 0.8f, 0.6f), false);

	APointLight* Church = GetWorld()->SpawnActor<APointLight>(FVector(400.f, 9100.f, 1500.f), FRotator::ZeroRotator);
	if (Church)
	{
		Church->SetMobility(EComponentMobility::Movable);
		if (UPointLightComponent* ChurchLight = Cast<UPointLightComponent>(Church->GetLightComponent()))
		{
			ChurchLight->SetMobility(EComponentMobility::Movable);
			ChurchLight->SetIntensity(9000.f);
			ChurchLight->SetAttenuationRadius(7000.f);
			ChurchLight->SetLightColor(FLinearColor(1.f, 0.78f, 0.48f));
			ChurchLight->SetCastShadows(false);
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
	SpawnLamp(TEXT("shadow"), FVector(480.f, 1500.f, 0.f), false);
	SpawnLamp(TEXT("prom"), FVector(1300.f, 2200.f, 0.f), false);
	SpawnLamp(TEXT("dock"), FVector(1400.f, 4000.f, 0.f), false);
	SpawnLamp(TEXT("office"), FVector(-1900.f, 2300.f, 40.f), false);
	SpawnLamp(TEXT("quay2"), FVector(800.f, 1100.f, 0.f), false);
	SpawnLamp(TEXT("quay3"), FVector(-200.f, 2700.f, 0.f), false);
	SpawnLamp(TEXT("west"), FVector(-1400.f, 1600.f, 0.f), false);
	SpawnLamp(TEXT("water"), FVector(1700.f, 3400.f, 0.f), false);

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
		Hostage->TryLoadMesh();
		Spawned.Add(Hostage);
	}

	SpawnPoint(EMNInteractKind::Manifest, TEXT("manifest"), FVector(-1900.f, 2150.f, 110.f), FText::FromString(TEXT("Photographier le manifeste")));
	SpawnPoint(EMNInteractKind::Tracker, TEXT("tracker"), FVector(380.f, 2300.f, 120.f), FText::FromString(TEXT("Poser le traceur sur MR-14")));
	SpawnPoint(EMNInteractKind::Hostage, TEXT("hostage"), FVector(-2000.f, 3100.f, 110.f), FText::FromString(TEXT("Libérer l'inspecteur")));
	SpawnPoint(EMNInteractKind::Door, TEXT("door"), FVector(-1250.f, 2500.f, 110.f), FText::FromString(TEXT("Composer le code")));
	SpawnPoint(EMNInteractKind::Exfil, TEXT("exfil"), FVector(1200.f, 4200.f, 120.f), FText::FromString(TEXT("Embarquer")));
	SpawnPoint(EMNInteractKind::HideSpot, TEXT("hide"), FVector(-900.f, 2400.f, 80.f), FText::FromString(TEXT("Cachette")));
	SpawnPoint(EMNInteractKind::Outfit, TEXT("outfit"), FVector(650.f, -40.f, 100.f), FText::FromString(TEXT("Enfiler la tenue")));

	FActorSpawnParameters HeroParams;
	HeroParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AMNCharacter* Hero = GetWorld()->SpawnActor<AMNCharacter>(StartLocation, FRotator(0.f, 90.f, 0.f), HeroParams))
	{
		Hero->UpdateCostume();
		Spawned.Add(Hero);
	}

	if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Mode->Say(TEXT("PHARE"), TEXT("Mathis, ici Phare. Vieux-Port, nuit. Le Groupe Méridien fait transiter Cassandre dans le conteneur MR-14."));
		Mode->Say(TEXT("PHARE"), TEXT("Manifeste, traceur, et l'inspecteur Morel. Le docker a une tenue. Le contrôleur du portail n'est pas dupe. Canot à l'est."));
	}
	LogBuildStats(TEXT("Marseille"));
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
	LogBuildStats(TEXT("Carriere"));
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

void AMNLevelDirector::FrameCamera(const FVector& Eye, const FVector& Focus, float Fov)
{
	if (!TitleCamera)
	{
		return;
	}
	TitleCamera->SetActorLocation(Eye);
	TitleCamera->SetActorRotation((Focus - Eye).Rotation());
	if (UCameraComponent* Cam = TitleCamera->GetCameraComponent())
	{
		Cam->SetFieldOfView(Fov);
	}
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetControlRotation((Focus - Eye).Rotation());
		PC->SetViewTarget(TitleCamera.Get());
	}
}

AMNGuard* AMNLevelDirector::FindGuard(FName Id) const
{
	for (const TObjectPtr<AActor>& Actor : Spawned)
	{
		if (AMNGuard* Guard = Cast<AMNGuard>(Actor.Get()))
		{
			if (Guard->GuardId == Id)
			{
				return Guard;
			}
		}
	}
	return nullptr;
}

void AMNLevelDirector::LogBuildStats(const TCHAR* Label) const
{
	int32 MeshActors = 0;
	int32 ValidMeshes = 0;
	int32 Lights = 0;
	int32 Guards = 0;
	int32 GuardMeshes = 0;
	int32 Hostages = 0;
	int32 HostageMeshes = 0;
	for (const TObjectPtr<AActor>& Actor : Spawned)
	{
		AActor* A = Actor.Get();
		if (!A)
		{
			continue;
		}
		if (const AStaticMeshActor* SM = Cast<AStaticMeshActor>(A))
		{
			++MeshActors;
			if (const UStaticMeshComponent* Comp = SM->GetStaticMeshComponent())
			{
				if (Comp->GetStaticMesh())
				{
					++ValidMeshes;
				}
			}
		}
		if (A->IsA<ALight>() || A->IsA<AMNShootableLight>())
		{
			++Lights;
		}
		if (const AMNGuard* Guard = Cast<AMNGuard>(A))
		{
			++Guards;
			if (MNMannequin::HasBody(Guard->GetMesh()))
			{
				++GuardMeshes;
			}
		}
		if (const AMNHostage* Hostage = Cast<AMNHostage>(A))
		{
			++Hostages;
			if (MNMannequin::HasBody(Hostage->GetMesh()))
			{
				++HostageMeshes;
			}
		}
	}
	int32 Heroes = 0;
	int32 HeroMeshes = 0;
	TArray<AActor*> HeroActors;
	UGameplayStatics::GetAllActorsOfClass(this, AMNCharacter::StaticClass(), HeroActors);
	for (AActor* Actor : HeroActors)
	{
		++Heroes;
		if (const AMNCharacter* Hero = Cast<AMNCharacter>(Actor))
		{
			if (MNMannequin::HasBody(Hero->GetMesh()))
			{
				++HeroMeshes;
			}
		}
	}
	UE_LOG(LogMeridien, Display, TEXT("Build %s : meshes %d/%d, lumieres %d, heros %d (mesh %d), gardes %d (mesh %d), otages %d (mesh %d)"),
		Label, ValidMeshes, MeshActors, Lights, Heroes, HeroMeshes, Guards, GuardMeshes, Hostages, HostageMeshes);
}

void AMNLevelDirector::PrepareShot(FName ShotName)
{
	AMNCharacter* Player = Cast<AMNCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	auto Place = [](AActor* Actor, const FVector& Loc, const FRotator& Rot)
	{
		if (!Actor)
		{
			return;
		}
		Actor->SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
		Actor->SetActorRotation(Rot);
	};
	SetShotKey(FVector::ZeroVector, 0.f, FLinearColor::White);
	const bool bNight = ShotName == TEXT("Night");
	if (Player)
	{
		Player->bNightVision = bNight;
		Player->bThermal = false;
		if (ShotName != TEXT("Disguise"))
		{
			Player->bDisguised = false;
			Player->UpdateCostume();
		}
	}
	if (UCameraComponent* Cam = TitleCamera ? TitleCamera->GetCameraComponent() : nullptr)
	{
		float User = 1.15f;
		if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
		{
			User = GI->Brightness;
		}
		MNMannequin::ApplyVision(Cam, bNight, false, User);
	}

	if (ShotName == TEXT("Title") || ShotName == TEXT("Rating"))
	{
		FrameCamera(FVector(2100.f, -900.f, 820.f), FVector(100.f, 2400.f, 180.f), 58.f);
		return;
	}
	if (ShotName == TEXT("Docks"))
	{
		Place(Player, FVector(480.f, 900.f, 100.f), FRotator(0.f, 80.f, 0.f));
		if (Player) Player->UnCrouch();
		FrameCamera(FVector(1100.f, 700.f, 260.f), FVector(-80.f, 1900.f, 160.f), 62.f);
		return;
	}
	if (ShotName == TEXT("Shadow"))
	{
		Place(Player, FVector(220.f, 1680.f, 100.f), FRotator(0.f, 90.f, 0.f));
		if (Player) Player->Crouch();
		Place(FindGuard(TEXT("prom")), FVector(260.f, 2200.f, 90.f), FRotator(0.f, 90.f, 0.f));
		SetShotKey(FVector(40.f, 2100.f, 320.f), 70000.f, FLinearColor(1.f, 0.55f, 0.2f));
		FrameCamera(FVector(780.f, 1450.f, 170.f), FVector(220.f, 1850.f, 110.f), 48.f);
		return;
	}
	if (ShotName == TEXT("Night"))
	{
		Place(Player, FVector(420.f, 1500.f, 100.f), FRotator(0.f, 70.f, 0.f));
		if (Player) Player->UnCrouch();
		Place(FindGuard(TEXT("prom")), FVector(180.f, 1900.f, 90.f), FRotator(0.f, -90.f, 0.f));
		SetShotKey(FVector(80.f, 2050.f, 340.f), 65000.f, FLinearColor(1.f, 0.58f, 0.22f));
		FrameCamera(FVector(900.f, 1300.f, 180.f), FVector(200.f, 1850.f, 140.f), 50.f);
		return;
	}
	if (ShotName == TEXT("Takedown"))
	{
		Place(FindGuard(TEXT("prom")), FVector(1180.f, 1500.f, 90.f), FRotator(0.f, 90.f, 0.f));
		Place(Player, FVector(1120.f, 1280.f, 100.f), FRotator(0.f, 90.f, 0.f));
		if (Player) Player->UnCrouch();
		FrameCamera(FVector(700.f, 1320.f, 160.f), FVector(1160.f, 1420.f, 120.f), 46.f);
		return;
	}
	if (ShotName == TEXT("Disguise"))
	{
		if (Player)
		{
			Player->bDisguised = true;
			Player->Suspicion = 0.4f;
			Player->UnCrouch();
			Player->UpdateCostume();
		}
		Place(Player, FVector(980.f, 620.f, 100.f), FRotator(0.f, -90.f, 0.f));
		Place(FindGuard(TEXT("docker")), FVector(760.f, 520.f, 90.f), FRotator(0.f, -70.f, 0.f));
		SetShotKey(FVector(870.f, 1100.f, 340.f), 20000.f, FLinearColor(1.f, 0.62f, 0.28f));
		FrameCamera(FVector(870.f, 1600.f, 260.f), FVector(870.f, 570.f, 120.f), 38.f);
		return;
	}
	if (ShotName == TEXT("Hostage"))
	{
		if (Player)
		{
			Player->UpdateCostume();
			Player->UnCrouch();
		}
		Place(Player, FVector(-1500.f, 1750.f, 100.f), FRotator(0.f, 80.f, 0.f));
		if (AMNGuard* Body = FindGuard(TEXT("office")))
		{
			Place(Body, FVector(-1680.f, 1900.f, 90.f), FRotator(0.f, 200.f, 0.f));
			Body->Neutralize(true);
		}
		TArray<AActor*> Hostages;
		UGameplayStatics::GetAllActorsOfClass(this, AMNHostage::StaticClass(), Hostages);
		if (Hostages.Num() > 0)
		{
			Place(Hostages[0], FVector(-1760.f, 1980.f, 100.f), FRotator(0.f, 210.f, 0.f));
		}
		SetShotKey(FVector(-1600.f, 1500.f, 320.f), 24000.f, FLinearColor(1.f, 0.78f, 0.5f));
		FrameCamera(FVector(-1100.f, 900.f, 280.f), FVector(-1630.f, 1860.f, 130.f), 36.f);
	}
}
