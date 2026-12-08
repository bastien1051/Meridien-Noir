#include "MNCharacter.h"
#include "MNGameInstance.h"
#include "MNGameMode.h"
#include "MNGuard.h"
#include "MNHostage.h"
#include "MNInteractPoint.h"
#include "MNShootableLight.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, const FName& Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}

	void MapNeg(UInputMappingContext* IMC, UInputAction* Action, const FKey& Key)
	{
		FEnhancedActionKeyMapping& Mapping = IMC->MapKey(Action, Key);
		UInputModifierNegate* Neg = NewObject<UInputModifierNegate>(IMC);
		Mapping.Modifiers.Add(Neg);
	}
}

AMNCharacter::AMNCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 480.f, 0.f);
	Move->MaxWalkSpeed = 200.f;
	Move->MaxWalkSpeedCrouched = 110.f;
	Move->NavAgentProps.bCanCrouch = true;
	Move->SetCrouchedHalfHeight(55.f);
	Move->JumpZVelocity = 0.f;
	Move->AirControl = 0.2f;

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(RootComponent);
	Boom->TargetArmLength = 280.f;
	Boom->SocketOffset = FVector(0.f, 45.f, 65.f);
	Boom->bUsePawnControlRotation = true;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 10.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	FollowCamera->SetupAttachment(Boom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(72.f);
}

void AMNCharacter::BeginPlay()
{
	Super::BeginPlay();
	LoadAppearance();
}

void AMNCharacter::LoadAppearance()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	MeshComp->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	MeshComp->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (USkeletalMesh* Body = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")))
	{
		MeshComp->SetSkeletalMesh(Body);
	}
	else if (USkeletalMesh* Alt = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny")))
	{
		MeshComp->SetSkeletalMesh(Alt);
	}
	if (UClass* ABP = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny.ABP_Manny_C")))
	{
		MeshComp->SetAnimInstanceClass(ABP);
	}
	else if (UClass* Alt = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Animations/ABP_Unarmed.ABP_Unarmed_C")))
	{
		MeshComp->SetAnimInstanceClass(Alt);
	}
}

void AMNCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (bInputReady)
	{
		return;
	}
	BuildInput();
	BindInput(PlayerInputComponent);
	bInputReady = true;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Sub->AddMappingContext(Mapping, 0);
			}
		}
	}
	if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
	{
		Reserve = GI->StartingReserve();
	}
}

void AMNCharacter::BuildInput()
{
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Meridien"));
	IA_Forward = MakeAction(this, TEXT("IA_Forward"), EInputActionValueType::Axis1D);
	IA_Right = MakeAction(this, TEXT("IA_Right"), EInputActionValueType::Axis1D);
	IA_Yaw = MakeAction(this, TEXT("IA_Yaw"), EInputActionValueType::Axis1D);
	IA_Pitch = MakeAction(this, TEXT("IA_Pitch"), EInputActionValueType::Axis1D);
	IA_Crouch = MakeAction(this, TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	IA_Sprint = MakeAction(this, TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	IA_Cover = MakeAction(this, TEXT("IA_Cover"), EInputActionValueType::Boolean);
	IA_Climb = MakeAction(this, TEXT("IA_Climb"), EInputActionValueType::Boolean);
	IA_Interact = MakeAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	IA_Kill = MakeAction(this, TEXT("IA_Kill"), EInputActionValueType::Boolean);
	IA_Grab = MakeAction(this, TEXT("IA_Grab"), EInputActionValueType::Boolean);
	IA_Aim = MakeAction(this, TEXT("IA_Aim"), EInputActionValueType::Boolean);
	IA_Fire = MakeAction(this, TEXT("IA_Fire"), EInputActionValueType::Boolean);
	IA_Reload = MakeAction(this, TEXT("IA_Reload"), EInputActionValueType::Boolean);
	IA_Melee = MakeAction(this, TEXT("IA_Melee"), EInputActionValueType::Boolean);
	IA_Block = MakeAction(this, TEXT("IA_Block"), EInputActionValueType::Boolean);
	IA_Night = MakeAction(this, TEXT("IA_Night"), EInputActionValueType::Boolean);
	IA_Thermal = MakeAction(this, TEXT("IA_Thermal"), EInputActionValueType::Boolean);
	IA_Pebble = MakeAction(this, TEXT("IA_Pebble"), EInputActionValueType::Boolean);

	Mapping->MapKey(IA_Forward, EKeys::W);
	Mapping->MapKey(IA_Forward, EKeys::Z);
	Mapping->MapKey(IA_Forward, EKeys::Gamepad_LeftY);
	MapNeg(Mapping, IA_Forward, EKeys::S);
	Mapping->MapKey(IA_Right, EKeys::D);
	Mapping->MapKey(IA_Right, EKeys::Gamepad_LeftX);
	MapNeg(Mapping, IA_Right, EKeys::A);
	MapNeg(Mapping, IA_Right, EKeys::Q);
	Mapping->MapKey(IA_Yaw, EKeys::MouseX);
	Mapping->MapKey(IA_Yaw, EKeys::Gamepad_RightX);
	Mapping->MapKey(IA_Pitch, EKeys::MouseY);
	Mapping->MapKey(IA_Pitch, EKeys::Gamepad_RightY);
	Mapping->MapKey(IA_Crouch, EKeys::LeftControl);
	Mapping->MapKey(IA_Crouch, EKeys::Gamepad_FaceButton_Right);
	Mapping->MapKey(IA_Sprint, EKeys::LeftShift);
	Mapping->MapKey(IA_Sprint, EKeys::Gamepad_LeftThumbstick);
	Mapping->MapKey(IA_Cover, EKeys::C);
	Mapping->MapKey(IA_Climb, EKeys::SpaceBar);
	Mapping->MapKey(IA_Climb, EKeys::Gamepad_FaceButton_Bottom);
	Mapping->MapKey(IA_Interact, EKeys::E);
	Mapping->MapKey(IA_Interact, EKeys::Gamepad_FaceButton_Left);
	Mapping->MapKey(IA_Kill, EKeys::F);
	Mapping->MapKey(IA_Kill, EKeys::Gamepad_FaceButton_Top);
	Mapping->MapKey(IA_Grab, EKeys::X);
	Mapping->MapKey(IA_Grab, EKeys::Gamepad_DPad_Left);
	Mapping->MapKey(IA_Aim, EKeys::RightMouseButton);
	Mapping->MapKey(IA_Aim, EKeys::Gamepad_LeftTrigger);
	Mapping->MapKey(IA_Fire, EKeys::LeftMouseButton);
	Mapping->MapKey(IA_Fire, EKeys::Gamepad_RightTrigger);
	Mapping->MapKey(IA_Reload, EKeys::R);
	Mapping->MapKey(IA_Reload, EKeys::Gamepad_Special_Left);
	Mapping->MapKey(IA_Melee, EKeys::V);
	Mapping->MapKey(IA_Melee, EKeys::Gamepad_RightShoulder);
	Mapping->MapKey(IA_Block, EKeys::LeftAlt);
	Mapping->MapKey(IA_Block, EKeys::Gamepad_LeftShoulder);
	Mapping->MapKey(IA_Night, EKeys::N);
	Mapping->MapKey(IA_Night, EKeys::Gamepad_DPad_Up);
	Mapping->MapKey(IA_Thermal, EKeys::T);
	Mapping->MapKey(IA_Thermal, EKeys::Gamepad_DPad_Down);
	Mapping->MapKey(IA_Pebble, EKeys::G);
	Mapping->MapKey(IA_Pebble, EKeys::Gamepad_RightThumbstick);
}

void AMNCharacter::BindInput(UInputComponent* PlayerInputComponent)
{
	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}
	EIC->BindAction(IA_Forward, ETriggerEvent::Triggered, this, &AMNCharacter::MoveForward);
	EIC->BindAction(IA_Right, ETriggerEvent::Triggered, this, &AMNCharacter::MoveRight);
	EIC->BindAction(IA_Yaw, ETriggerEvent::Triggered, this, &AMNCharacter::LookYaw);
	EIC->BindAction(IA_Pitch, ETriggerEvent::Triggered, this, &AMNCharacter::LookPitch);
	EIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &AMNCharacter::OnCrouch);
	EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AMNCharacter::OnSprintStarted);
	EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AMNCharacter::OnSprintCompleted);
	EIC->BindAction(IA_Cover, ETriggerEvent::Started, this, &AMNCharacter::OnCover);
	EIC->BindAction(IA_Climb, ETriggerEvent::Started, this, &AMNCharacter::OnClimb);
	EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &AMNCharacter::OnInteract);
	EIC->BindAction(IA_Kill, ETriggerEvent::Started, this, &AMNCharacter::OnKill);
	EIC->BindAction(IA_Grab, ETriggerEvent::Started, this, &AMNCharacter::OnGrab);
	EIC->BindAction(IA_Aim, ETriggerEvent::Started, this, &AMNCharacter::OnAimStarted);
	EIC->BindAction(IA_Aim, ETriggerEvent::Completed, this, &AMNCharacter::OnAimCompleted);
	EIC->BindAction(IA_Fire, ETriggerEvent::Started, this, &AMNCharacter::OnFire);
	EIC->BindAction(IA_Reload, ETriggerEvent::Started, this, &AMNCharacter::OnReload);
	EIC->BindAction(IA_Melee, ETriggerEvent::Started, this, &AMNCharacter::OnMelee);
	EIC->BindAction(IA_Block, ETriggerEvent::Started, this, &AMNCharacter::OnBlockStarted);
	EIC->BindAction(IA_Block, ETriggerEvent::Completed, this, &AMNCharacter::OnBlockCompleted);
	EIC->BindAction(IA_Night, ETriggerEvent::Started, this, &AMNCharacter::OnNight);
	EIC->BindAction(IA_Thermal, ETriggerEvent::Started, this, &AMNCharacter::OnThermal);
	EIC->BindAction(IA_Pebble, ETriggerEvent::Started, this, &AMNCharacter::OnPebble);
}

void AMNCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bAlive)
	{
		return;
	}
	bSprinting = bSprintHeld && !bIsCrouched && !bAiming && !bCarrying && GetVelocity().Size2D() > 20.f;
	GetCharacterMovement()->MaxWalkSpeed = bIsCrouched ? 110.f : (bSprinting ? 520.f : (bAiming ? 140.f : 200.f));
	if (bCarrying)
	{
		GetCharacterMovement()->MaxWalkSpeed *= 0.7f;
	}
	GetCharacterMovement()->bOrientRotationToMovement = !bAiming && !bInCover;
	bUseControllerRotationYaw = bAiming;
	RefreshExposure();
	EmitMoveNoise(DeltaSeconds);
	if (!bDisguised)
	{
		Suspicion = 0.f;
	}
	else
	{
		Suspicion = FMath::Max(0.f, Suspicion - DeltaSeconds * 0.12f);
	}
	if (bReloading)
	{
		ReloadLeft -= DeltaSeconds;
		if (ReloadLeft <= 0.f)
		{
			FinishReload();
		}
	}
	MeleeCooldown = FMath::Max(0.f, MeleeCooldown - DeltaSeconds);
	HurtLock = FMath::Max(0.f, HurtLock - DeltaSeconds);
	if (FollowCamera)
	{
		FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, bAiming ? 52.f : 72.f, DeltaSeconds, 8.f));
	}
	if (Health < 100.f && HurtLock <= 0.f)
	{
		bool bDanger = false;
		TArray<AActor*> Guards;
		UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
		for (AActor* A : Guards)
		{
			if (AMNGuard* G = Cast<AMNGuard>(A))
			{
				if (G->IsAlert())
				{
					bDanger = true;
					break;
				}
			}
		}
		if (!bDanger)
		{
			Health = FMath::Min(100.f, Health + 6.f * DeltaSeconds);
		}
	}
	RefreshVision();
	if (Carried && IsValid(Carried))
	{
		Carried->SetActorLocation(GetActorLocation() + GetActorRightVector() * 30.f + FVector(0, 0, 40.f));
	}
}

void AMNCharacter::RefreshExposure()
{
	float Lux = 0.1f;
	TArray<AMNShootableLight*> Lights;
	AMNShootableLight::GetAll(GetWorld(), Lights);
	const FVector Chest = GetActorLocation() + FVector(0, 0, 60.f);
	for (AMNShootableLight* L : Lights)
	{
		if (!L || !L->bLit)
		{
			continue;
		}
		const float Dist = FVector::Dist(Chest, L->GetBulbLocation());
		if (Dist > L->Range)
		{
			continue;
		}
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(MNLight), false, this);
		Params.AddIgnoredActor(L);
		if (GetWorld()->LineTraceSingleByChannel(Hit, L->GetBulbLocation(), Chest, ECC_Visibility, Params))
		{
			continue;
		}
		Lux += FMath::Pow(1.f - Dist / L->Range, 1.3f) * L->Lux;
	}
	if (bIsCrouched) Lux *= 0.45f;
	if (bInCover) Lux *= 0.6f;
	if (bSprinting) Lux *= 1.1f;
	LightExposure = FMath::Clamp(Lux, 0.f, 1.f);
	NoiseLevel = bIsCrouched ? 0.08f : (bSprinting ? 0.78f : (GetVelocity().Size2D() > 30.f ? 0.28f : 0.f));
}

void AMNCharacter::EmitMoveNoise(float DeltaSeconds)
{
	NoiseTick -= DeltaSeconds;
	if (NoiseTick > 0.f || NoiseLevel < 0.15f)
	{
		return;
	}
	NoiseTick = 0.4f;
	const float Radius = bSprinting ? 900.f : (bIsCrouched ? 180.f : 420.f);
	UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), NoiseLevel, this, Radius);
}

void AMNCharacter::RefreshVision()
{
	if (!FollowCamera)
	{
		return;
	}
	FPostProcessSettings& PP = FollowCamera->PostProcessSettings;
	FollowCamera->PostProcessBlendWeight = (bNightVision || bThermal) ? 1.f : 0.f;
	PP.bOverride_ColorSaturation = true;
	PP.bOverride_ColorGain = true;
	PP.bOverride_SceneColorTint = true;
	PP.bOverride_AutoExposureBias = true;
	float Bias = 1.05f;
	if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
	{
		Bias = GI->Brightness;
	}
	if (bNightVision)
	{
		PP.ColorSaturation = FVector4(0.2f, 1.f, 0.25f, 1.f);
		PP.ColorGain = FVector4(0.4f, 1.6f, 0.45f, 1.f);
		PP.SceneColorTint = FLinearColor(0.15f, 1.f, 0.3f);
		PP.AutoExposureBias = Bias + 1.2f;
	}
	else if (bThermal)
	{
		PP.ColorSaturation = FVector4(1.2f, 0.4f, 0.2f, 1.f);
		PP.ColorGain = FVector4(1.4f, 0.7f, 0.3f, 1.f);
		PP.SceneColorTint = FLinearColor(1.f, 0.55f, 0.25f);
		PP.AutoExposureBias = Bias + 0.4f;
	}
	else
	{
		PP.ColorSaturation = FVector4(1.f, 1.f, 1.f, 1.f);
		PP.ColorGain = FVector4(1.f, 1.f, 1.f, 1.f);
		PP.SceneColorTint = FLinearColor::White;
		PP.AutoExposureBias = Bias;
		FollowCamera->PostProcessBlendWeight = 1.f;
	}
}

void AMNCharacter::MoveForward(const FInputActionValue& Value)
{
	if (!bAlive) return;
	const float V = Value.Get<float>();
	if (FMath::Abs(V) < 0.05f) return;
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), V);
}

void AMNCharacter::MoveRight(const FInputActionValue& Value)
{
	if (!bAlive) return;
	const float V = Value.Get<float>();
	if (FMath::Abs(V) < 0.05f) return;
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	FVector Right = FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
	if (bInCover)
	{
		Right = FVector::VectorPlaneProject(Right, CoverNormal).GetSafeNormal();
	}
	AddMovementInput(Right, V);
}

void AMNCharacter::LookYaw(const FInputActionValue& Value)
{
	UMNGameInstance* GI = GetGameInstance<UMNGameInstance>();
	const float Scale = GI ? GI->MouseSensitivity : 0.12f;
	const float Stick = GI ? GI->StickSensitivity : 70.f;
	float Yaw = Value.Get<float>();
	if (FMath::Abs(Yaw) > 2.f)
	{
		Yaw *= Scale;
	}
	else
	{
		Yaw *= Stick * GetWorld()->GetDeltaSeconds();
	}
	AddControllerYawInput(Yaw);
}

void AMNCharacter::LookPitch(const FInputActionValue& Value)
{
	UMNGameInstance* GI = GetGameInstance<UMNGameInstance>();
	const float Scale = GI ? GI->MouseSensitivity : 0.12f;
	const float Stick = GI ? GI->StickSensitivity : 70.f;
	float Pitch = Value.Get<float>();
	const float Sign = (GI && GI->bInvertY) ? 1.f : -1.f;
	if (FMath::Abs(Pitch) > 2.f)
	{
		Pitch *= Scale * Sign;
	}
	else
	{
		Pitch *= Stick * GetWorld()->GetDeltaSeconds() * Sign;
	}
	AddControllerPitchInput(Pitch);
}

void AMNCharacter::OnCrouch()
{
	if (bIsCrouched) UnCrouch();
	else Crouch();
	bInCover = false;
}

void AMNCharacter::OnSprintStarted() { bSprintHeld = true; }
void AMNCharacter::OnSprintCompleted() { bSprintHeld = false; }
void AMNCharacter::OnCover() { TryCover(); }
void AMNCharacter::OnClimb() { TryClimb(); }
void AMNCharacter::OnInteract() { DoPrimary(); }
void AMNCharacter::OnKill() { DoKill(); }
void AMNCharacter::OnGrab() { DoGrab(); }
void AMNCharacter::OnAimStarted() { bAiming = true; }
void AMNCharacter::OnAimCompleted() { bAiming = false; }
void AMNCharacter::OnBlockStarted() { bBlocking = true; bAiming = false; }
void AMNCharacter::OnBlockCompleted() { bBlocking = false; }
void AMNCharacter::OnNight()
{
	bNightVision = !bNightVision;
	if (bNightVision) bThermal = false;
}
void AMNCharacter::OnThermal()
{
	bThermal = !bThermal;
	if (bThermal) bNightVision = false;
}

void AMNCharacter::TryCover()
{
	if (bInCover)
	{
		bInCover = false;
		return;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MNCover), false, this);
	const FVector Origin = GetActorLocation() + FVector(0, 0, 50.f);
	for (int32 i = 0; i < 12; ++i)
	{
		const float Ang = (2.f * PI * i) / 12.f;
		const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Dir * 90.f, ECC_Visibility, Params) && FMath::Abs(Hit.ImpactNormal.Z) < 0.4f)
		{
			CoverNormal = FVector(Hit.ImpactNormal.X, Hit.ImpactNormal.Y, 0.f).GetSafeNormal();
			bInCover = true;
			Crouch();
			return;
		}
	}
}

void AMNCharacter::TryClimb()
{
	if (bCarrying) return;
	const FVector Fwd = GetActorForwardVector();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MNClimb), false, this);
	FHitResult Low;
	const FVector LowStart = GetActorLocation() + FVector(0, 0, 40.f);
	if (!GetWorld()->LineTraceSingleByChannel(Low, LowStart, LowStart + Fwd * 90.f, ECC_Visibility, Params))
	{
		return;
	}
	FHitResult High;
	const FVector HighStart = GetActorLocation() + FVector(0, 0, 170.f);
	if (GetWorld()->LineTraceSingleByChannel(High, HighStart, HighStart + Fwd * 90.f, ECC_Visibility, Params))
	{
		return;
	}
	const FVector TopStart = Low.ImpactPoint + Fwd * 35.f + FVector(0, 0, 200.f);
	FHitResult Top;
	if (!GetWorld()->LineTraceSingleByChannel(Top, TopStart, TopStart - FVector(0, 0, 240.f), ECC_Visibility, Params))
	{
		return;
	}
	const float H = Top.ImpactPoint.Z - GetActorLocation().Z;
	if (H < 30.f || H > 170.f)
	{
		return;
	}
	SetActorLocation(Top.ImpactPoint + FVector(0, 0, 96.f) + Fwd * 20.f, false, nullptr, ETeleportType::TeleportPhysics);
	UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), 0.35f, this, 350.f);
}

void AMNCharacter::DoPrimary()
{
	if (!bAlive) return;
	if (Grabbed && IsValid(Grabbed) && Grabbed->bKnowsCode)
	{
		if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
			{
				GI->bKnowsDoorCode = true;
			}
			Mode->Say(Grabbed->Callsign, TEXT("D'accord ! Le code du bureau est 7, 4, 2, 1."));
		}
		return;
	}
	if (Grabbed && IsValid(Grabbed))
	{
		if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			Mode->Say(Grabbed->Callsign, TEXT("Je ne sais rien. Je fais la ronde, c'est tout."));
		}
		return;
	}
	if (AMNGuard* Back = FindBackstab())
	{
		Back->Neutralize(false);
		if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			Mode->Say(TEXT(""), TEXT("Assommé."));
		}
		return;
	}
	if (bCarrying && Carried)
	{
		Carried->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Carried->SetActorLocation(GetActorLocation() + GetActorForwardVector() * 80.f);
		TArray<AActor*> Points;
		UGameplayStatics::GetAllActorsOfClass(this, AMNInteractPoint::StaticClass(), Points);
		for (AActor* A : Points)
		{
			AMNInteractPoint* P = Cast<AMNInteractPoint>(A);
			if (P && P->Kind == EMNInteractKind::HideSpot && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 180.f)
			{
				Carried->bHiddenBody = true;
				Carried->SetActorLocation(P->GetActorLocation());
				Carried->SetActorHiddenInGame(true);
				if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
				{
					Mode->Say(TEXT(""), TEXT("Corps dissimulé."));
				}
				break;
			}
		}
		bCarrying = false;
		Carried = nullptr;
		return;
	}
	if (AMNInteractPoint* Point = FindInteract())
	{
		if (!Point->bEnabled) return;
		AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this));
		switch (Point->Kind)
		{
		case EMNInteractKind::Manifest:
			if (Mode) { Mode->CompleteObjective(TEXT("manifest")); Mode->Say(TEXT("QUARTZ"), TEXT("Cliché reçu. MR-14, scellé Cassandre, destination Fos.")); }
			break;
		case EMNInteractKind::Tracker:
			if (Mode) { Mode->CompleteObjective(TEXT("tracker")); Mode->Say(TEXT("QUARTZ"), TEXT("Traceur calé. Signal propre.")); }
			break;
		case EMNInteractKind::Hostage:
		{
			TArray<AActor*> Hostages;
			UGameplayStatics::GetAllActorsOfClass(this, AMNHostage::StaticClass(), Hostages);
			for (AActor* A : Hostages)
			{
				if (AMNHostage* H = Cast<AMNHostage>(A))
				{
					if (FVector::Dist(H->GetActorLocation(), Point->GetActorLocation()) < 400.f)
					{
						H->FreeHostage();
					}
				}
			}
			break;
		}
		case EMNInteractKind::Door:
			if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
			{
				if (GI->bKnowsDoorCode)
				{
					Point->bEnabled = false;
					if (Mode) Mode->Say(TEXT("QUARTZ"), TEXT("Serrure ouverte. Le code 7421 est accepté."));
				}
				else if (Mode)
				{
					Mode->Say(TEXT(""), TEXT("Digicode verrouillé. Maîtrisez le brigadier et interrogez-le."));
				}
			}
			break;
		case EMNInteractKind::Exfil:
			if (Mode) Mode->FinishMission();
			break;
		case EMNInteractKind::Outfit:
			bDisguised = true;
			if (Mode) Mode->Say(TEXT("MATHIS"), TEXT("Tenue de docker. Je marche, je ne cours pas."));
			break;
		default:
			break;
		}
	}
}

void AMNCharacter::DoKill()
{
	if (Grabbed && IsValid(Grabbed))
	{
		Grabbed->Neutralize(true);
		Grabbed = nullptr;
		return;
	}
	if (AMNGuard* Back = FindBackstab())
	{
		Back->Neutralize(true);
		if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			Mode->Say(TEXT(""), TEXT("Neutralisé."));
		}
	}
}

void AMNCharacter::DoGrab()
{
	if (Grabbed && IsValid(Grabbed))
	{
		Grabbed->bGrabbed = false;
		Grabbed->SetState(EMNGuardState::Alerte);
		Grabbed = nullptr;
		return;
	}
	if (AMNGuard* Back = FindBackstab())
	{
		Grabbed = Back;
		Back->bGrabbed = true;
		return;
	}
	TArray<AActor*> Guards;
	UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
	for (AActor* A : Guards)
	{
		AMNGuard* G = Cast<AMNGuard>(A);
		if (G && G->bDown && G->bCivilian && !bDisguised && FVector::Dist(G->GetActorLocation(), GetActorLocation()) < 160.f)
		{
			bDisguised = true;
			if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
			{
				Mode->Say(TEXT("MATHIS"), TEXT("Tenue de docker. Je marche, je ne cours pas."));
			}
			return;
		}
		if (G && G->bDown && !bCarrying && FVector::Dist(G->GetActorLocation(), GetActorLocation()) < 160.f)
		{
			Carried = G;
			bCarrying = true;
			G->bHiddenBody = false;
			G->SetActorHiddenInGame(false);
			return;
		}
	}
	if (bDisguised && !FindInteract() && !FindBackstab())
	{
		bDisguised = false;
	}
}

AMNGuard* AMNCharacter::FindBackstab() const
{
	AMNGuard* Best = nullptr;
	float BestD = 160.f;
	const FVector Fwd = GetActorForwardVector();
	TArray<AActor*> Guards;
	UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
	for (AActor* A : Guards)
	{
		AMNGuard* G = Cast<AMNGuard>(A);
		if (!G || G->bDown || G->bGrabbed) continue;
		const FVector To = G->GetActorLocation() - GetActorLocation();
		const float D = To.Size2D();
		if (D > BestD || D < 10.f) continue;
		if (FVector::DotProduct(Fwd, To.GetSafeNormal2D()) < 0.35f) continue;
		const FVector GuardFwd = G->GetActorForwardVector();
		const FVector FromGuard = (GetActorLocation() - G->GetActorLocation()).GetSafeNormal2D();
		if (FVector::DotProduct(GuardFwd, FromGuard) > -0.35f) continue;
		Best = G;
		BestD = D;
	}
	return Best;
}

AMNInteractPoint* AMNCharacter::FindInteract() const
{
	AMNInteractPoint* Best = nullptr;
	float BestD = 220.f;
	TArray<AActor*> Points;
	UGameplayStatics::GetAllActorsOfClass(this, AMNInteractPoint::StaticClass(), Points);
	for (AActor* A : Points)
	{
		AMNInteractPoint* P = Cast<AMNInteractPoint>(A);
		if (!P || !P->bEnabled) continue;
		const float D = FVector::Dist2D(P->GetActorLocation(), GetActorLocation());
		if (D < BestD)
		{
			BestD = D;
			Best = P;
		}
	}
	return Best;
}

void AMNCharacter::OnFire()
{
	if (!bAlive || bReloading) return;
	if (Mag <= 0)
	{
		OnReload();
		return;
	}
	--Mag;
	const FVector Start = FollowCamera ? FollowCamera->GetComponentLocation() : GetActorLocation();
	FVector Dir = FollowCamera ? FollowCamera->GetForwardVector() : GetActorForwardVector();
	if (!bAiming)
	{
		Dir = (Dir + FMath::VRand() * 0.03f).GetSafeNormal();
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MNFire), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Dir * 8000.f, ECC_Visibility, Params))
	{
		if (AMNShootableLight* Light = Cast<AMNShootableLight>(Hit.GetActor()))
		{
			Light->ShootOut();
		}
		else if (AMNGuard* G = Cast<AMNGuard>(Hit.GetActor()))
		{
			const bool bHead = Hit.ImpactPoint.Z > G->GetActorLocation().Z + 70.f;
			G->TakeDamage(bHead ? 80.f : 28.f, FDamageEvent(), GetController(), this);
		}
	}
	UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), 0.55f, this, 800.f);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetHapticsByValue(0.4f, 0.35f, EControllerHand::Right);
	}
}

void AMNCharacter::OnReload()
{
	if (bReloading || Mag >= 12 || Reserve <= 0) return;
	bReloading = true;
	ReloadLeft = 1.25f;
}

void AMNCharacter::FinishReload()
{
	bReloading = false;
	const int32 Need = 12 - Mag;
	const int32 Take = FMath::Min(Need, Reserve);
	Mag += Take;
	Reserve -= Take;
}

void AMNCharacter::OnMelee()
{
	if (MeleeCooldown > 0.f || !bAlive) return;
	MeleeCooldown = 0.48f;
	++MeleeHitsDone;
	const FVector Fwd = GetActorForwardVector();
	TArray<AActor*> Guards;
	UGameplayStatics::GetAllActorsOfClass(this, AMNGuard::StaticClass(), Guards);
	for (AActor* A : Guards)
	{
		AMNGuard* G = Cast<AMNGuard>(A);
		if (!G || G->bDown) continue;
		const FVector To = G->GetActorLocation() - GetActorLocation();
		if (To.Size2D() < 200.f && FVector::DotProduct(Fwd, To.GetSafeNormal2D()) > 0.2f)
		{
			G->ApplyMelee(this);
		}
	}
	UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), 0.32f, this, 320.f);
}

void AMNCharacter::OnPebble()
{
	const FVector Start = FollowCamera ? FollowCamera->GetComponentLocation() : GetActorLocation();
	const FVector Dir = FollowCamera ? FollowCamera->GetForwardVector() : GetActorForwardVector();
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MNPebble), false, this);
	FVector Pos = Start + Dir * 900.f;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Dir * 1400.f, ECC_Visibility, Params))
	{
		Pos = Hit.ImpactPoint;
	}
	UAISense_Hearing::ReportNoiseEvent(this, Pos, 0.8f, this, 900.f);
}

void AMNCharacter::NoteDisguiseWatch(float Delta, float Distance, bool bSprintFlag)
{
	float Bump = 0.f;
	if (bSprintFlag) Bump += 0.45f;
	if (bAiming) Bump += 0.7f;
	if (bCarrying) Bump += 0.5f;
	if (bIsCrouched) Bump += 0.2f;
	if (Distance < 220.f) Bump += 0.3f;
	else if (Distance < 450.f) Bump += 0.1f;
	if (Bump > 0.f)
	{
		float Rate = 0.55f;
		if (UMNGameInstance* GI = GetGameInstance<UMNGameInstance>())
		{
			Rate = GI->DetectRate();
		}
		Suspicion = FMath::Min(1.f, Suspicion + Bump * Delta * Rate);
	}
}

void AMNCharacter::ApplyHurt(float Amount, AActor* From)
{
	if (!bAlive || HurtLock > 0.f) return;
	if (bBlocking)
	{
		if (AMNGuard* G = Cast<AMNGuard>(From))
		{
			G->Stun = FMath::Max(G->Stun, 1.1f);
		}
		return;
	}
	HurtLock = 0.35f;
	Health -= Amount;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetHapticsByValue(0.6f, 0.7f, EControllerHand::Left);
	}
	if (Health <= 0.f)
	{
		bAlive = false;
		Health = 0.f;
		if (AMNGameMode* Mode = Cast<AMNGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			Mode->Say(TEXT(""), TEXT("Vous êtes hors de combat."));
			Mode->LoadCheckpoint();
		}
	}
}

float AMNCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	ApplyHurt(DamageAmount, DamageCauser);
	return DamageAmount;
}

FString AMNCharacter::GetPrompt() const
{
	const bool bPad = GetGameInstance<UMNGameInstance>() && GetGameInstance<UMNGameInstance>()->bUsingGamepad;
	auto Key = [bPad](const TCHAR* Kb, const TCHAR* Pad) { return FString(bPad ? Pad : Kb); };
	if (Grabbed)
	{
		return FString::Printf(TEXT("%s Interroger    %s Neutraliser    %s Relâcher"), *Key(TEXT("E"), TEXT("Carré")), *Key(TEXT("F"), TEXT("Triangle")), *Key(TEXT("X"), TEXT("Gauche")));
	}
	if (FindBackstab())
	{
		return FString::Printf(TEXT("%s Assommer    %s Neutraliser    %s Maîtriser"), *Key(TEXT("E"), TEXT("Carré")), *Key(TEXT("F"), TEXT("Triangle")), *Key(TEXT("X"), TEXT("Gauche")));
	}
	if (bCarrying)
	{
		return FString::Printf(TEXT("%s Déposer ou cacher le corps"), *Key(TEXT("E"), TEXT("Carré")));
	}
	if (AMNInteractPoint* P = FindInteract())
	{
		return FString::Printf(TEXT("%s %s"), *Key(TEXT("E"), TEXT("Carré")), *P->Prompt.ToString());
	}
	if (bDisguised)
	{
		return FString::Printf(TEXT("%s Retirer la tenue"), *Key(TEXT("X"), TEXT("Gauche")));
	}
	return FString();
}
