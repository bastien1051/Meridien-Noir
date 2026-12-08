#include "MNMannequin.h"
#include "MeridienNoir.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "MNCharacter.h"
#include "MNGuard.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace
{
	template <typename T>
	T* LoadFirst(const TCHAR* const* Paths, int32 Count)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (T* Asset = LoadObject<T>(nullptr, Paths[Index], nullptr, LOAD_NoWarn))
			{
				return Asset;
			}
		}
		return nullptr;
	}

	const TCHAR* RoleName(EMNCostume Costume)
	{
		switch (Costume)
		{
		case EMNCostume::Guard: return TEXT("Guard");
		case EMNCostume::Hostage: return TEXT("Hostage");
		case EMNCostume::Hero: return TEXT("Hero");
		default: return nullptr;
		}
	}

	bool IsAnimClipName(const FString& Name)
	{
		return Name == TEXT("Idle") || Name == TEXT("Walk") || Name == TEXT("Run")
			|| Name == TEXT("Crouch_Walk") || Name == TEXT("Death")
			|| Name.StartsWith(TEXT("Idle_")) || Name.StartsWith(TEXT("Walk_"))
			|| Name.StartsWith(TEXT("Run_")) || Name.StartsWith(TEXT("Crouch_Walk_"))
			|| Name.StartsWith(TEXT("Death_"));
	}

	USkeletalMesh* LoadBody(EMNCostume Costume)
	{
		if (const TCHAR* Role = RoleName(Costume))
		{
			const FString Custom = FString::Printf(TEXT("/Game/Characters/Custom/%s/%s.%s"), Role, Role, Role);
			if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Custom, nullptr, LOAD_NoWarn))
			{
				return Mesh;
			}
			const FString Folder = FString::Printf(TEXT("/Game/Characters/Custom/%s"), Role);
			FAssetRegistryModule& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
			TArray<FString> Scan;
			Scan.Add(Folder);
			Assets.Get().ScanPathsSynchronous(Scan, true);
			TArray<FAssetData> Found;
			Assets.Get().GetAssetsByPath(*Folder, Found, true);
			USkeletalMesh* Best = nullptr;
			float BestScore = -1.f;
			for (const FAssetData& Data : Found)
			{
				if (IsAnimClipName(Data.AssetName.ToString()))
				{
					continue;
				}
				USkeletalMesh* Mesh = Cast<USkeletalMesh>(Data.GetAsset());
				if (!Mesh)
				{
					continue;
				}
				const float Score = Mesh->GetBounds().BoxExtent.SizeSquared();
				if (Score > BestScore)
				{
					Best = Mesh;
					BestScore = Score;
				}
			}
			if (Best)
			{
				UE_LOG(LogMeridien, Display, TEXT("Mesh %s : repli %s"), Role, *Best->GetPathName());
				return Best;
			}
		}
		static const TCHAR* Paths[] = {
			TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"),
			TEXT("/MoverTests/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"),
			TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"),
			TEXT("/MoverTests/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"),
		};
		return LoadFirst<USkeletalMesh>(Paths, UE_ARRAY_COUNT(Paths));
	}

	bool ClipHasSkeleton(const UAnimationAsset* Clip)
	{
		return Clip && Clip->GetSkeleton() != nullptr;
	}

	UAnimationAsset* LoadNamedClip(const FString& Folder, const FString& Name)
	{
		const FString Direct = FString::Printf(TEXT("%s/%s.%s"), *Folder, *Name, *Name);
		if (UAnimationAsset* Clip = LoadObject<UAnimationAsset>(nullptr, *Direct, nullptr, LOAD_NoWarn))
		{
			if (ClipHasSkeleton(Clip))
			{
				return Clip;
			}
		}
		return nullptr;
	}

	UAnimationAsset* LoadRoleAnim(EMNCostume Costume, const TCHAR* Token)
	{
		if (const TCHAR* Role = RoleName(Costume))
		{
			const FString Folder = FString::Printf(TEXT("/Game/Characters/Custom/%s"), Role);
			if (UAnimationAsset* Clip = LoadNamedClip(Folder, Token))
			{
				return Clip;
			}
			if (UAnimationAsset* Clip = LoadNamedClip(Folder, FString(Token) + TEXT("_Anim")))
			{
				return Clip;
			}
			FAssetRegistryModule& Assets = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
			TArray<FString> Scan;
			Scan.Add(Folder);
			Assets.Get().ScanPathsSynchronous(Scan, true);
			TArray<FAssetData> Found;
			Assets.Get().GetAssetsByPath(*Folder, Found, true);
			const FString AnimName = FString(Token) + TEXT("_Anim");
			for (const FAssetData& Data : Found)
			{
				const FString Name = Data.AssetName.ToString();
				if (!Name.Equals(Token, ESearchCase::IgnoreCase) && !Name.Equals(AnimName, ESearchCase::IgnoreCase))
				{
					continue;
				}
				if (UAnimationAsset* Clip = Cast<UAnimationAsset>(Data.GetAsset()))
				{
					if (ClipHasSkeleton(Clip))
					{
						return Clip;
					}
				}
			}
		}
		return nullptr;
	}

	bool IsCustomMesh(const USkeletalMesh* Mesh)
	{
		return Mesh && Mesh->GetPathName().Contains(TEXT("/Game/Characters/Custom/"));
	}

	void FinishMesh(USkeletalMesh* Body)
	{
#if WITH_EDITOR
		if (!Body || !Body->IsCompiling())
		{
			return;
		}
		UE_LOG(LogMeridien, Display, TEXT("Mesh %s : compilation"), *Body->GetName());
		FAssetCompilingManager::Get().FinishAllCompilation();
#endif
		if (Body)
		{
			UE_LOG(LogMeridien, Display, TEXT("Mesh %s pret"), *Body->GetName());
		}
	}
}

void UMNMannequinAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	LoadClips();
}

void UMNMannequinAnimInstance::LoadClips()
{
	const USkeletalMesh* Body = nullptr;
	if (const USkeletalMeshComponent* Comp = GetSkelMeshComponent())
	{
		Body = Comp->GetSkeletalMeshAsset();
	}
	const bool bCustom = IsCustomMesh(Body);
	const bool bIdle = LoadRoleAnim(Costume, TEXT("Idle")) != nullptr;
	const bool bWalk = LoadRoleAnim(Costume, TEXT("Walk")) != nullptr;
	const bool bRun = LoadRoleAnim(Costume, TEXT("Run")) != nullptr;
	const bool bCrouch = LoadRoleAnim(Costume, TEXT("Crouch_Walk")) != nullptr;
	const bool bDeath = LoadRoleAnim(Costume, TEXT("Death")) != nullptr;
	Idle = bIdle ? LoadRoleAnim(Costume, TEXT("Idle")) : nullptr;
	Walk = bWalk ? LoadRoleAnim(Costume, TEXT("Walk")) : nullptr;
	Run = bRun ? LoadRoleAnim(Costume, TEXT("Run")) : nullptr;
	CrouchWalk = bCrouch ? LoadRoleAnim(Costume, TEXT("Crouch_Walk")) : nullptr;
	Death = bDeath ? LoadRoleAnim(Costume, TEXT("Death")) : nullptr;
	if (!bCustom)
	{
		if (!Idle)
		{
			static const TCHAR* IdlePaths[] = {
				TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Idle.MM_Idle"),
				TEXT("/MoverTests/Characters/Mannequins/Animations/Manny/MM_Idle.MM_Idle"),
			};
			Idle = LoadFirst<UAnimationAsset>(IdlePaths, UE_ARRAY_COUNT(IdlePaths));
		}
		if (!Walk)
		{
			static const TCHAR* WalkPaths[] = {
				TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Walk_Fwd.MM_Walk_Fwd"),
				TEXT("/MoverTests/Characters/Mannequins/Animations/Manny/MM_Walk_Fwd.MM_Walk_Fwd"),
			};
			Walk = LoadFirst<UAnimationAsset>(WalkPaths, UE_ARRAY_COUNT(WalkPaths));
		}
		if (!Run)
		{
			static const TCHAR* RunPaths[] = {
				TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Run_Fwd.MM_Run_Fwd"),
				TEXT("/MoverTests/Characters/Mannequins/Animations/Manny/MM_Run_Fwd.MM_Run_Fwd"),
			};
			Run = LoadFirst<UAnimationAsset>(RunPaths, UE_ARRAY_COUNT(RunPaths));
		}
		if (!Walk && !Run)
		{
			static const TCHAR* BlendPaths[] = {
				TEXT("/Game/Characters/Mannequins/Animations/Manny/BS_MM_WalkRun.BS_MM_WalkRun"),
				TEXT("/MoverTests/Characters/Mannequins/Animations/Manny/BS_MM_WalkRun.BS_MM_WalkRun"),
			};
			WalkRun = LoadFirst<UBlendSpace>(BlendPaths, UE_ARRAY_COUNT(BlendPaths));
		}
	}
	bDeathHeld = false;
	Current = nullptr;
	UE_LOG(LogMeridien, Display, TEXT("Clips %s : idle %s, walk %s, run %s, crouch %s, mort %s"),
		RoleName(Costume) ? RoleName(Costume) : TEXT("Manny"),
		bIdle ? TEXT("ok") : TEXT("absent"),
		bWalk ? TEXT("ok") : TEXT("absent"),
		bRun ? TEXT("ok") : TEXT("absent"),
		bCrouch ? TEXT("ok") : TEXT("absent"),
		bDeath ? TEXT("ok") : TEXT("absent"));
}

void UMNMannequinAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (USkeletalMeshComponent* BodyMesh = GetSkelMeshComponent())
	{
		const bool bCustom = IsCustomMesh(BodyMesh->GetSkeletalMeshAsset());
		if (!bCustom && TintFrames < 8)
		{
			++TintFrames;
			MNMannequin::ApplyTint(BodyMesh, BodyTint);
		}
	}
	const ACharacter* Char = Cast<ACharacter>(TryGetPawnOwner());
	const float Speed = Char ? Char->GetVelocity().Size2D() : 0.f;
	const bool bCrouch = Char && Char->bIsCrouched;
	bool bDead = false;
	if (const AMNCharacter* Hero = Cast<AMNCharacter>(Char))
	{
		bDead = !Hero->bAlive;
	}
	if (const AMNGuard* Guard = Cast<AMNGuard>(Char))
	{
		bDead = Guard->bDown;
	}

	if (bDead && Death)
	{
		if (const UAnimSequenceBase* Seq = Cast<UAnimSequenceBase>(Death.Get()))
		{
			const float Length = Seq->GetPlayLength();
			if (Current.Get() != Death.Get())
			{
				SetAnimationAsset(Death.Get(), false, 1.f);
				SetPlaying(true);
				Current = Death;
				bDeathHeld = false;
			}
			else if (!bDeathHeld && Length > 0.f && GetCurrentTime() >= Length - 0.05f)
			{
				SetPlaying(false);
				SetPosition(FMath::Max(0.f, Length - 0.02f), false);
				bDeathHeld = true;
			}
		}
		return;
	}
	bDeathHeld = false;

	UAnimationAsset* Desired = Idle.Get();
	bool bLoop = true;
	if (bCrouch && CrouchWalk)
	{
		Desired = CrouchWalk.Get();
	}
	else if (!bCrouch)
	{
		if (WalkRun && Speed > 25.f)
		{
			Desired = WalkRun.Get();
		}
		else if (Run && Speed > 340.f)
		{
			Desired = Run.Get();
		}
		else if (Walk && Speed > 25.f)
		{
			Desired = Walk.Get();
		}
	}
	if (!Desired)
	{
		Desired = WalkRun ? static_cast<UAnimationAsset*>(WalkRun.Get()) : Walk.Get();
	}
	if (Desired && (Desired != Current.Get() || (!bLoop && Current.Get() != Death.Get())))
	{
		SetAnimationAsset(Desired, bLoop, 1.f);
		Current = Desired;
	}
	if (WalkRun && Current.Get() == WalkRun.Get())
	{
		SetBlendSpacePosition(FVector(Speed, 0.f, 0.f));
	}

	if (USkeletalMeshComponent* MeshComp = GetSkelMeshComponent())
	{
		if (bCrouch && !CrouchWalk)
		{
			MeshComp->SetRelativeScale3D(FVector(1.f, 1.f, 0.74f));
			MeshComp->SetRelativeLocation(FVector(0.f, 0.f, -78.f));
		}
		else
		{
			MeshComp->SetRelativeScale3D(FVector::OneVector);
			MeshComp->SetRelativeLocation(FVector(0.f, 0.f, -88.f));
		}
	}
}

void MNMannequin::ApplyTint(USkeletalMeshComponent* MeshComp, const FLinearColor& Tint)
{
	if (!MeshComp)
	{
		return;
	}
	UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn);
	if (!Parent)
	{
		Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Character.M_Character"), nullptr, LOAD_NoWarn);
	}
	if (!Parent)
	{
		return;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, MeshComp);
	MID->SetVectorParameterValue(TEXT("BaseColor"), Tint);
	MID->SetVectorParameterValue(TEXT("Color"), Tint);
	const int32 Slots = FMath::Max(MeshComp->GetNumMaterials(), 1);
	for (int32 Index = 0; Index < Slots; ++Index)
	{
		MeshComp->SetMaterial(Index, MID);
	}
}

namespace
{
	void ClearGear(USkeletalMeshComponent* MeshComp)
	{
		TArray<USceneComponent*> Kids;
		MeshComp->GetChildrenComponents(false, Kids);
		for (USceneComponent* Kid : Kids)
		{
			if (Kid && Kid->ComponentHasTag(TEXT("MNGear")))
			{
				Kid->DestroyComponent();
			}
		}
	}

	void AddGear(USkeletalMeshComponent* Body, const TCHAR* MeshPath, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color, const FLinearColor& Emissive)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath, nullptr, LOAD_NoWarn);
		if (!Body || !Mesh || !Body->GetOwner())
		{
			return;
		}
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Body->GetOwner());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		const FName Socket = Body->DoesSocketExist(TEXT("head")) ? FName(TEXT("head")) : NAME_None;
		Part->SetupAttachment(Body, Socket);
		FVector Place = Loc;
		if (Socket.IsNone())
		{
			Place.Z += 150.f;
		}
		Part->SetRelativeLocation(Place);
		Part->SetRelativeRotation(Rot);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->ComponentTags.Add(TEXT("MNGear"));
		Part->RegisterComponent();
		UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn);
		if (!Parent)
		{
			Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Surface.M_Surface"), nullptr, LOAD_NoWarn);
		}
		if (Parent)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, Part);
			MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("Emissive"), Emissive);
			Part->SetMaterial(0, MID);
		}
	}
}

void MNMannequin::Dress(USkeletalMeshComponent* MeshComp, const FLinearColor& Tint, const TCHAR* Who, EMNCostume Costume)
{
	if (!MeshComp)
	{
		UE_LOG(LogMeridien, Warning, TEXT("Personnage %s : composant mesh absent"), Who);
		return;
	}
	MeshComp->SetRelativeLocation(FVector(0.f, 0.f, -88.f));
	MeshComp->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	MeshComp->SetRelativeScale3D(FVector::OneVector);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	USkeletalMesh* Body = LoadBody(Costume);
	const bool bCustom = IsCustomMesh(Body);
	if (Body)
	{
		FinishMesh(Body);
		MeshComp->SetVisibility(true);
		MeshComp->SetSkeletalMeshAsset(Body);
		MeshComp->SetAnimInstanceClass(UMNMannequinAnimInstance::StaticClass());
		MeshComp->InitAnim(true);
		if (UMNMannequinAnimInstance* Anim = Cast<UMNMannequinAnimInstance>(MeshComp->GetAnimInstance()))
		{
			Anim->BodyTint = Tint;
			Anim->Costume = Costume;
			Anim->TintFrames = 0;
			Anim->LoadClips();
		}
	}
	if (!bCustom)
	{
		ApplyTint(MeshComp, Tint);
	}
	ClearGear(MeshComp);
	if (!bCustom && Costume == EMNCostume::Hero)
	{
		const FLinearColor Lens(0.15f, 1.f, 0.35f);
		const FLinearColor Glow(0.2f, 2.f, 0.4f);
		const FRotator Face(0.f, 90.f, 90.f);
		const FVector Size(0.06f, 0.06f, 0.02f);
		AddGear(MeshComp, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(11.f, -3.2f, -6.f), Face, Size, Lens, Glow);
		AddGear(MeshComp, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(11.f, 0.f, -6.f), Face, Size, Lens, Glow);
		AddGear(MeshComp, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(11.f, 3.2f, -6.f), Face, Size, Lens, Glow);
	}
	UE_LOG(LogMeridien, Display, TEXT("Personnage %s : mesh %s"), Who, Body ? *Body->GetPathName() : TEXT("ABSENT"));
}

bool MNMannequin::HasBody(const USkeletalMeshComponent* MeshComp)
{
	return MeshComp && MeshComp->GetSkeletalMeshAsset() != nullptr;
}

void MNMannequin::ApplyVision(UCameraComponent* Camera, bool bNightVision, bool bThermal, float UserBrightness)
{
	if (!Camera)
	{
		return;
	}
	FPostProcessSettings& PP = Camera->PostProcessSettings;
	const float EV = FMath::Clamp((UserBrightness - 1.15f) * 1.4f, -1.f, 1.f);
	if (!bNightVision && !bThermal)
	{
		PP.bOverride_ColorSaturation = false;
		PP.bOverride_ColorContrast = false;
		PP.bOverride_ColorGain = false;
		PP.bOverride_SceneColorTint = false;
		PP.bOverride_FilmGrainIntensity = false;
		PP.bOverride_VignetteIntensity = false;
		PP.bOverride_BloomIntensity = false;
		PP.bOverride_AutoExposureBias = true;
		PP.AutoExposureBias = EV;
		Camera->PostProcessBlendWeight = 0.35f;
		return;
	}
	Camera->PostProcessBlendWeight = 1.f;
	PP.bOverride_ColorSaturation = true;
	PP.bOverride_ColorContrast = true;
	PP.bOverride_ColorGain = true;
	PP.bOverride_SceneColorTint = true;
	PP.bOverride_FilmGrainIntensity = true;
	PP.bOverride_VignetteIntensity = true;
	PP.bOverride_BloomIntensity = true;
	PP.bOverride_BloomThreshold = true;
	PP.bOverride_AutoExposureBias = true;
	if (bNightVision)
	{
		PP.ColorSaturation = FVector4(0.15f, 0.9f, 0.22f, 1.f);
		PP.ColorContrast = FVector4(1.05f, 1.12f, 1.02f, 1.f);
		PP.ColorGain = FVector4(0.55f, 0.95f, 0.6f, 1.f);
		PP.SceneColorTint = FLinearColor(0.62f, 1.f, 0.7f);
		PP.FilmGrainIntensity = 0.55f;
		PP.VignetteIntensity = 0.48f;
		PP.BloomIntensity = 0.35f;
		PP.BloomThreshold = 0.7f;
		PP.AutoExposureBias = EV + 1.3f;
	}
	else
	{
		PP.ColorSaturation = FVector4(1.15f, 0.55f, 0.25f, 1.f);
		PP.ColorContrast = FVector4(1.2f, 1.05f, 0.9f, 1.f);
		PP.ColorGain = FVector4(1.15f, 0.72f, 0.4f, 1.f);
		PP.SceneColorTint = FLinearColor(1.f, 0.72f, 0.45f);
		PP.FilmGrainIntensity = 0.2f;
		PP.VignetteIntensity = 0.35f;
		PP.BloomIntensity = 0.35f;
		PP.BloomThreshold = 0.6f;
		PP.AutoExposureBias = EV + 0.15f;
	}
}
