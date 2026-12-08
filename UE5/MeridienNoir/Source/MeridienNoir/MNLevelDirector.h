#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MNTypes.h"
#include "MNLevelDirector.generated.h"

class AMNCharacter;
class AMNGuard;
class AMNHostage;
class AMNShootableLight;
class AMNInteractPoint;
class UMNSaveGame;
class ACameraActor;
class APointLight;
class UStaticMesh;
struct FMNFabFit;

UCLASS()
class MERIDIENNOIR_API AMNLevelDirector : public AActor
{
	GENERATED_BODY()

public:
	AMNLevelDirector();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY()
	EMNLevelId LevelId = EMNLevelId::None;

	UPROPERTY()
	TObjectPtr<ACameraActor> TitleCamera;

	UPROPERTY()
	TObjectPtr<APointLight> ShotKey;

	UPROPERTY()
	FString TrainingPrompt;

	UPROPERTY()
	int32 TrainingStep = 0;

	UPROPERTY()
	bool bTrainingDone = false;

	void BuildMarseille();
	void BuildTraining();
	void ClearSpawned();
	FVector PlayerStart() const { return StartLocation; }
	void ApplySave(UMNSaveGame* Save);
	void FillSave(UMNSaveGame* Save) const;
	void PrepareShot(FName ShotName);
	void LogBuildStats(const TCHAR* Label) const;

protected:
	UPROPERTY()
	TArray<TObjectPtr<AActor>> Spawned;

	FVector StartLocation = FVector(0.f, -800.f, 120.f);
	bool bDoorOpen = false;

	AActor* SpawnMesh(const FVector& Loc, const FVector& Scale, const FRotator& Rot, UStaticMesh* Mesh, const FLinearColor& Color, bool bBlock, float Roughness = 0.8f, float Metallic = 0.f, float UVScale = 1.f, const TCHAR* Diffuse = nullptr, const TCHAR* Normal = nullptr, const TCHAR* Rough = nullptr);
	void SpawnContainer(const FVector& Ground, float YawDeg, const FLinearColor& Tint, int32 Floors);
	void DressFacade(const FVector& Center, const FVector& Scale);
	bool LoadFab(const TCHAR* Folder, float TargetCm, bool bByHeight, FMNFabFit& Out);
	AActor* SpawnFab(const FMNFabFit& Fit, const FVector& GroundCenter, const FRotator& Rot, bool bBlock);
	int32 TileFab(const FMNFabFit& Fit, const FVector& From, const FVector& To, const TCHAR* Label);
	void SpawnFacadeDoors(const FVector& Center, const FVector& Scale);
	bool SpawnProp(const TCHAR* Id, const FVector& Loc, const FRotator& Rot, float ExtraScale = 1.f);
	void SetShotKey(const FVector& Loc, float Intensity, const FLinearColor& Color);
	AMNShootableLight* SpawnLamp(const FName& Id, const FVector& Loc, bool bShadow);
	AMNGuard* SpawnGuard(const FName& Id, const FString& Name, const FVector& Loc, const TArray<FVector>& Path, bool bEnf, bool bCiv, bool bCode, bool bDummy);
	AMNInteractPoint* SpawnPoint(EMNInteractKind Kind, const FName& Id, const FVector& Loc, const FText& Prompt);
	void SpawnSky();
	void StripDefaultLighting();
	void FrameCamera(const FVector& Eye, const FVector& Focus, float Fov);
	AMNGuard* FindGuard(FName Id) const;
	void ApplyColor(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness, float Metallic, float UVScale, const TCHAR* Diffuse, const TCHAR* Normal, const TCHAR* Rough);
	static UStaticMesh* LoadPropMesh(const TCHAR* Id);
	UStaticMesh* CubeMesh();
	UStaticMesh* CylinderMesh();
	UStaticMesh* SphereMesh();
};
