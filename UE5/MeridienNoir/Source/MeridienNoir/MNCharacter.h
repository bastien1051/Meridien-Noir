#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MNCharacter.generated.h"

class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UCameraComponent;
class AMNGuard;
class AMNInteractPoint;

UCLASS()
class MERIDIENNOIR_API AMNCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMNCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> Boom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	float Health = 100.f;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	int32 Mag = 12;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	int32 Reserve = 24;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bDisguised = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	float Suspicion = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	float LightExposure = 0.12f;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	float NoiseLevel = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bSprinting = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bInCover = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bAiming = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bBlocking = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bNightVision = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bThermal = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bAlive = true;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bCarrying = false;

	UPROPERTY(VisibleAnywhere, Category = "Etat")
	bool bReloading = false;

	UPROPERTY()
	TObjectPtr<AMNGuard> Carried;

	UPROPERTY()
	TObjectPtr<AMNGuard> Grabbed;

	float GetExposure() const { return LightExposure; }
	void UpdateCostume();
	FString GetPrompt() const;
	void ApplyHurt(float Amount, AActor* From);
	void NoteDisguiseWatch(float Delta, float Distance, bool bSprintFlag);

protected:
	void BuildInput();
	void BindInput(UInputComponent* PlayerInputComponent);
	void LoadAppearance();
	void RefreshVision();
	void RefreshExposure();
	void EmitMoveNoise(float DeltaSeconds);

	void MoveForward(const struct FInputActionValue& Value);
	void MoveRight(const struct FInputActionValue& Value);
	void LookYaw(const struct FInputActionValue& Value);
	void LookPitch(const struct FInputActionValue& Value);
	void OnCrouch();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnCover();
	void OnClimb();
	void OnInteract();
	void OnKill();
	void OnGrab();
	void OnAimStarted();
	void OnAimCompleted();
	void OnFire();
	void OnReload();
	void OnMelee();
	void OnBlockStarted();
	void OnBlockCompleted();
	void OnNight();
	void OnThermal();
	void OnPebble();

	void TryClimb();
	void TryCover();
	void DoPrimary();
	void DoKill();
	void DoGrab();
	AMNGuard* FindBackstab() const;
	AMNInteractPoint* FindInteract() const;
	void FinishReload();

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Mapping;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Forward;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Right;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Yaw;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Pitch;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Crouch;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Sprint;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Cover;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Climb;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Interact;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Kill;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Grab;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Aim;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Fire;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Reload;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Melee;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Block;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Night;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Thermal;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Pebble;

	bool bInputReady = false;
	bool bSprintHeld = false;
	float ReloadLeft = 0.f;
	float MeleeCooldown = 0.f;
	float NoiseTick = 0.f;
	float HurtLock = 0.f;
	int32 MeleeHitsDone = 0;
	FVector CoverNormal = FVector::ZeroVector;
};
