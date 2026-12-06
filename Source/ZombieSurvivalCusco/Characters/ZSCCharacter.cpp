// Zombie Survival Cusco - personaje humano jugable en tercera persona.

#include "ZSCCharacter.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCAnimInstance.h"
#include "ZSCRagdoll.h"
#include "ZSCInteractable.h"
#include "ZSCWeaponComponent.h"
#include "ZSCWeaponTypes.h"
#include "ZSCSurvivalComponent.h"
#include "ZSCInventoryComponent.h"
#include "ZSCCharacterProfiles.h"
#include "ZSCGameInstance.h"
#include "ZSCSettingsSave.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCEnvironment.h"
#include "Components/SpotLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/OverlapResult.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Perception/AISense_Hearing.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "UObject/ConstructorHelpers.h"

AZSCCharacter::AZSCCharacter()
{
	// Tick: transición suave de la cámara al apuntar y modo de giro.
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	// Los disparos usan la malla (huesos), no la cápsula.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ZSC::ShotChannel, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ZSC::ShotChannel, ECR_Block);

	Weapons = CreateDefaultSubobject<UZSCWeaponComponent>(TEXT("Armas"));
	Survival = CreateDefaultSubobject<UZSCSurvivalComponent>(TEXT("Supervivencia"));
	Inventory = CreateDefaultSubobject<UZSCInventoryComponent>(TEXT("Inventario"));

	// El personaje no gira con la cámara; gira hacia donde se mueve.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 500.f, 0.f);
	Movement->JumpZVelocity = 450.f;
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->MinAnalogWalkSpeed = 20.f;
	Movement->BrakingDecelerationWalking = 2000.f;
	Movement->BrakingDecelerationFalling = 1500.f;
	// Calles con pendiente y escalones (Cusco): ángulo máximo y altura de escalón.
	Movement->SetWalkableFloorAngle(50.f);
	Movement->MaxStepHeight = 45.f;
	// Agacharse
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(60.f);
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;

	// Cámara en tercera persona por encima del hombro derecho.
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 65.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->ProbeSize = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(90.f);

	// --- Recursos por defecto (se pueden cambiar en un Blueprint hijo) ---
	// Maniquí 3D de Epic incluido con Unreal Engine 5, animado por UZSCAnimInstance
	// (locomoción, agachado, salto, apuntar, disparo, recarga, golpes y muerte).
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (MannyMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(MannyMesh.Object);
	}
	GetMesh()->SetAnimInstanceClass(UZSCAnimInstance::StaticClass());
	// El modelo mira hacia +Y; se alinea con el frente de la cápsula (+X) y se apoya en el suelo.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));

	// Linterna (sin sombras para no costar rendimiento en pantalla dividida).
	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Linterna"));
	Flashlight->SetupAttachment(GetCapsuleComponent());
	Flashlight->SetRelativeLocation(FVector(35.f, 18.f, 45.f));
	Flashlight->SetUsingAbsoluteRotation(true);
	// Caída suave (no cuadrática): de cerca no deja en blanco al compañero ni a los zombis.
	Flashlight->SetUseInverseSquaredFalloff(false);
	Flashlight->SetLightFalloffExponent(2.f);
	Flashlight->SetIntensity(28.f);
	Flashlight->SetAttenuationRadius(2200.f);
	Flashlight->SetInnerConeAngle(14.f);
	Flashlight->SetOuterConeAngle(27.f);
	Flashlight->SetLightColor(FLinearColor(1.f, 0.93f, 0.8f));
	Flashlight->SetCastShadows(false);
	Flashlight->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UInputAction> IAMove(TEXT("/Game/Input/Actions/IA_Move.IA_Move"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IALook(TEXT("/Game/Input/Actions/IA_Look.IA_Look"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAMouseLook(TEXT("/Game/Input/Actions/IA_MouseLook.IA_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAJump(TEXT("/Game/Input/Actions/IA_Jump.IA_Jump"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IASprint(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Sprint.IA_Sprint"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IACrouch(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Crouch.IA_Crouch"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAAim(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Aim.IA_Aim"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAFire(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Fire.IA_Fire"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAReload(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Reload.IA_Reload"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAInteract(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Interact.IA_Interact"));
	MoveAction = IAMove.Object;
	LookAction = IALook.Object;
	MouseLookAction = IAMouseLook.Object;
	JumpAction = IAJump.Object;
	SprintAction = IASprint.Object;
	CrouchAction = IACrouch.Object;
	AimAction = IAAim.Object;
	FireAction = IAFire.Object;
	ReloadAction = IAReload.Object;
	InteractAction = IAInteract.Object;

	static ConstructorHelpers::FObjectFinder<UInputAction> IANext(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_NextWeapon.IA_NextWeapon"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAPrev(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_PrevWeapon.IA_PrevWeapon"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAW1(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Weapon1.IA_Weapon1"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAW2(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Weapon2.IA_Weapon2"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAW3(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_Weapon3.IA_Weapon3"));
	NextWeaponAction = IANext.Object;
	PrevWeaponAction = IAPrev.Object;
	SelectWeaponActions = { IAW1.Object, IAW2.Object, IAW3.Object };

	static ConstructorHelpers::FObjectFinder<UInputAction> IAUseItem(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_UseItem.IA_UseItem"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IANextItem(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_NextItem.IA_NextItem"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAPrevItem(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_PrevItem.IA_PrevItem"));
	static ConstructorHelpers::FObjectFinder<UInputAction> IAGiveItem(TEXT("/Game/ZombieSurvivalCusco/Input/Actions/IA_GiveItem.IA_GiveItem"));
	UseItemAction = IAUseItem.Object;
	NextItemAction = IANextItem.Object;
	PrevItemAction = IAPrevItem.Object;
	GiveItemAction = IAGiveItem.Object;
}

void AZSCCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogZSC, Error, TEXT("%s: no se encontró EnhancedInputComponent; revisa DefaultInput.ini."), *GetNameSafe(this));
		return;
	}

	// Avisar si falta algún recurso de entrada (por ejemplo, un asset borrado o movido).
	for (const UInputAction* Action : { MoveAction.Get(), LookAction.Get(), MouseLookAction.Get(), JumpAction.Get(), SprintAction.Get(), CrouchAction.Get(),
		AimAction.Get(), FireAction.Get(), ReloadAction.Get(), InteractAction.Get(), NextWeaponAction.Get(), PrevWeaponAction.Get(),
		UseItemAction.Get(), NextItemAction.Get(), PrevItemAction.Get(), GiveItemAction.Get() })
	{
		if (!Action)
		{
			UE_LOG(LogZSC, Warning, TEXT("%s: hay una acción de entrada sin asignar."), *GetNameSafe(this));
			break;
		}
	}

	if (MoveAction) { Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AZSCCharacter::Move); }
	if (LookAction) { Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AZSCCharacter::Look); }
	if (MouseLookAction) { Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AZSCCharacter::Look); }

	if (JumpAction)
	{
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AZSCCharacter::TryJump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}

	if (SprintAction)
	{
		Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AZSCCharacter::StartSprint);
		Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AZSCCharacter::StopSprint);
	}

	if (CrouchAction)
	{
		Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &AZSCCharacter::ToggleCrouch);
	}

	if (AimAction)
	{
		Input->BindAction(AimAction, ETriggerEvent::Started, this, &AZSCCharacter::StartAim);
		Input->BindAction(AimAction, ETriggerEvent::Completed, this, &AZSCCharacter::StopAim);
	}
	// Pulsar: un disparo (todas las armas). Mantener: fuego continuo solo con armas automáticas.
	if (FireAction)
	{
		Input->BindAction(FireAction, ETriggerEvent::Started, this, &AZSCCharacter::FirePressed);
		Input->BindAction(FireAction, ETriggerEvent::Triggered, this, &AZSCCharacter::FireHeld);
	}
	if (ReloadAction) { Input->BindAction(ReloadAction, ETriggerEvent::Started, this, &AZSCCharacter::Reload); }
	if (NextWeaponAction) { Input->BindAction(NextWeaponAction, ETriggerEvent::Started, this, &AZSCCharacter::NextWeapon); }
	if (PrevWeaponAction) { Input->BindAction(PrevWeaponAction, ETriggerEvent::Started, this, &AZSCCharacter::PrevWeapon); }
	void (AZSCCharacter::*SelectFuncs[])() = { &AZSCCharacter::SelectWeapon1, &AZSCCharacter::SelectWeapon2, &AZSCCharacter::SelectWeapon3 };
	for (int32 Index = 0; Index < SelectWeaponActions.Num() && Index < UE_ARRAY_COUNT(SelectFuncs); ++Index)
	{
		if (SelectWeaponActions[Index])
		{
			Input->BindAction(SelectWeaponActions[Index], ETriggerEvent::Started, this, SelectFuncs[Index]);
		}
	}
	if (InteractAction) { Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AZSCCharacter::Interact); }
	if (UseItemAction) { Input->BindAction(UseItemAction, ETriggerEvent::Started, this, &AZSCCharacter::UseItem); }
	if (NextItemAction) { Input->BindAction(NextItemAction, ETriggerEvent::Started, this, &AZSCCharacter::NextItem); }
	if (PrevItemAction) { Input->BindAction(PrevItemAction, ETriggerEvent::Started, this, &AZSCCharacter::PrevItem); }
	if (GiveItemAction) { Input->BindAction(GiveItemAction, ETriggerEvent::Started, this, &AZSCCharacter::GiveItem); }
}

void AZSCCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Aplica las velocidades configuradas (pueden haberse cambiado en un Blueprint hijo).
	UpdateMaxWalkSpeed();

	Survival->OnHealthDepleted.AddDynamic(this, &AZSCCharacter::HandleHealthDepleted);
	DefaultArmLength = CameraBoom->TargetArmLength;
	DefaultFieldOfView = FollowCamera->FieldOfView;
}

void AZSCCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateRotationMode();

	// El arma va en la mano al apuntar, disparar, recargar o cambiar de arma; si no, en la funda/espalda.
	if (!bIsDead)
	{
		Weapons->SetWeaponInHand(IsWeaponRaised() || Weapons->IsReloading() || Weapons->IsEquipping());
	}

	// Correr gasta resistencia; agotado, el personaje vuelve a caminar.
	const bool bRunning = bIsSprinting && !bIsDead && GetVelocity().Size2D() > WalkSpeed && !GetCharacterMovement()->IsFalling();
	Survival->SetSprinting(bRunning);
	if (bIsSprinting && !Survival->CanSprint())
	{
		bIsSprinting = false;
	}
	// Velocidad según estado (correr, apuntar, usar un objeto...).
	UpdateMaxWalkSpeed();

	// Correr hace ruido: los zombis cercanos lo oyen (agachado no).
	if (bRunning)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now >= NextFootstepNoiseTime)
		{
			NextFootstepNoiseTime = Now + 0.5;
			UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), 0.6f, this, SprintNoiseRange, TEXT("pasos corriendo"));
		}
	}

	UpdateFootsteps(DeltaSeconds);
	UpdateFlashlight();

	// Acercar la cámara al apuntar.
	const bool bZoom = bIsAiming && !bIsDead;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, bZoom ? AimArmLength : DefaultArmLength, DeltaSeconds, CameraZoomSpeed);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, bZoom ? AimFieldOfView : DefaultFieldOfView, DeltaSeconds, CameraZoomSpeed));
}

bool AZSCCharacter::IsReloading() const
{
	return Weapons && Weapons->IsReloading();
}

bool AZSCCharacter::IsWeaponRaised() const
{
	if (bIsDead || !Weapons || !Weapons->GetCurrentWeapon())
	{
		return false;
	}
	const UWorld* World = GetWorld();
	return bIsAiming || (World && World->GetTimeSeconds() < WeaponRaisedUntil);
}

void AZSCCharacter::UpdateRotationMode()
{
	// Con el arma levantada el personaje mira hacia la cámara y se desplaza de lado (strafe);
	// si no, gira hacia donde camina.
	const bool bStrafe = IsWeaponRaised();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Movement->bOrientRotationToMovement == bStrafe)
	{
		Movement->bOrientRotationToMovement = !bStrafe;
		Movement->bUseControllerDesiredRotation = bStrafe;
		Movement->RotationRate = FRotator(0.f, bStrafe ? 720.f : 500.f, 0.f);
		UpdateMaxWalkSpeed();
	}
}

UZSCAnimInstance* AZSCCharacter::GetZSCAnimInstance() const
{
	return GetMesh() ? Cast<UZSCAnimInstance>(GetMesh()->GetAnimInstance()) : nullptr;
}

void AZSCCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}

	// Moverse relativo a la cámara (solo el giro horizontal).
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AZSCCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	// Sensibilidad e inversión del eje vertical (Configuración del menú).
	float Sensitivity = 1.f;
	float PitchSign = 1.f;
	if (const UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this))
	{
		if (const UZSCSettingsSave* Settings = GameInstance->GetSettings())
		{
			Sensitivity = Settings->LookSensitivity;
			PitchSign = Settings->bInvertY ? -1.f : 1.f;
		}
	}
	AddControllerYawInput(Axis.X * Sensitivity);
	AddControllerPitchInput(Axis.Y * Sensitivity * PitchSign);
}

void AZSCCharacter::StartSprint()
{
	if (bIsAiming || bIsDead || !Survival->CanSprint() || Inventory->IsUsingItem())
	{
		return; // no se corre apuntando, agotado o usando un objeto
	}
	// Correr cancela el agachado.
	if (bIsCrouched)
	{
		UnCrouch();
	}
	bIsSprinting = true;
	UpdateMaxWalkSpeed();
}

void AZSCCharacter::StopSprint()
{
	bIsSprinting = false;
	UpdateMaxWalkSpeed();
}

void AZSCCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else if (!GetCharacterMovement()->IsFalling())
	{
		Crouch();
	}
}

void AZSCCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	// Agacharse detiene la carrera.
	bIsSprinting = false;
	UpdateMaxWalkSpeed();
	UE_LOG(LogZSC, Log, TEXT("%s: agachado."), *GetNameSafe(this));
}

void AZSCCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UE_LOG(LogZSC, Log, TEXT("%s: de pie."), *GetNameSafe(this));
}

void AZSCCharacter::UpdateMaxWalkSpeed()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Inventory && Inventory->IsUsingItem())
	{
		Movement->MaxWalkSpeed = UseItemWalkSpeed;
	}
	else if (IsWeaponRaised())
	{
		Movement->MaxWalkSpeed = AimWalkSpeed;
	}
	else
	{
		Movement->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	}
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;
}

void AZSCCharacter::StartAim()
{
	if (bIsDead)
	{
		return;
	}
	bIsAiming = true;
	bIsSprinting = false;
	UpdateRotationMode();
	UpdateMaxWalkSpeed();
	UE_LOG(LogZSC, Log, TEXT("%s: apuntando."), *GetNameSafe(this));
}

void AZSCCharacter::StopAim()
{
	if (!bIsAiming)
	{
		return;
	}
	bIsAiming = false;
	UpdateRotationMode();
	UpdateMaxWalkSpeed();
	UE_LOG(LogZSC, Log, TEXT("%s: deja de apuntar."), *GetNameSafe(this));
}

void AZSCCharacter::FirePressed()
{
	HandleFire(true);
}

void AZSCCharacter::FireHeld()
{
	HandleFire(false);
}

void AZSCCharacter::HandleFire(bool bJustPressed)
{
	if (bIsDead || Inventory->IsUsingItem() || !Weapons->HandleTrigger(bJustPressed, bIsAiming))
	{
		return;
	}
	// Tras disparar, el arma sigue levantada un momento (el personaje encara la cámara).
	WeaponRaisedUntil = GetWorld()->GetTimeSeconds() + RaiseAfterFireTime;
	bIsSprinting = false;
	UpdateRotationMode();
	UpdateMaxWalkSpeed();
}

void AZSCCharacter::Reload()
{
	if (!bIsDead && !Inventory->IsUsingItem() && Weapons->StartReload())
	{
		bIsSprinting = false;
		UpdateMaxWalkSpeed();
	}
}

void AZSCCharacter::NextWeapon()
{
	if (!bIsDead) { Weapons->CycleWeapon(1); }
}

void AZSCCharacter::PrevWeapon()
{
	if (!bIsDead) { Weapons->CycleWeapon(-1); }
}

void AZSCCharacter::SelectWeapon1()
{
	if (!bIsDead) { Weapons->EquipWeapon(EZSCWeaponType::Pistol); }
}

void AZSCCharacter::SelectWeapon2()
{
	if (!bIsDead) { Weapons->EquipWeapon(EZSCWeaponType::Shotgun); }
}

void AZSCCharacter::SelectWeapon3()
{
	if (!bIsDead) { Weapons->EquipWeapon(EZSCWeaponType::Rifle); }
}

void AZSCCharacter::Interact()
{
	if (bIsDead || !Controller)
	{
		return;
	}

	// Rayo desde la cámara hacia donde mira el jugador, limitado a InteractDistance del personaje.
	const FVector ViewStart = FollowCamera->GetComponentLocation();
	const FVector ViewDir = Controller->GetControlRotation().Vector();
	const float CameraToCharacter = FVector::Dist(ViewStart, GetActorLocation());
	const FVector ViewEnd = ViewStart + ViewDir * (CameraToCharacter + InteractDistance);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ZSCInteract), false, this);
	FHitResult Hit;
	// Esfera pequeña en vez de rayo: los objetos pequeños del suelo son más fáciles de apuntar.
	if (GetWorld()->SweepSingleByChannel(Hit, ViewStart, ViewEnd, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(InteractRadius), Params))
	{
		AActor* Target = Hit.GetActor();
		if (Target && Target->Implements<UZSCInteractable>())
		{
			UE_LOG(LogZSC, Log, TEXT("%s: interactúa con %s."), *GetNameSafe(this), *GetNameSafe(Target));
			IZSCInteractable::Execute_Interact(Target, this);
			return;
		}
	}

	// Si el rayo no encuentra nada (por ejemplo, un objeto pequeño en el suelo que la cámara no
	// alcanza), se elige el objeto interactuable más cercano delante del personaje, en la
	// dirección en la que mira la cámara.
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByChannel(Overlaps, GetActorLocation(), FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(InteractDistance), Params);
	const FVector ViewDir2D = ViewDir.GetSafeNormal2D();
	AActor* Best = nullptr;
	float BestScore = -1.f;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || !Candidate->Implements<UZSCInteractable>())
		{
			continue;
		}
		const FVector ToCandidate = Candidate->GetActorLocation() - GetActorLocation();
		const float Alignment = FVector::DotProduct(ToCandidate.GetSafeNormal2D(), ViewDir2D);
		if (Alignment < 0.5f) // dentro de unos 60° a cada lado
		{
			continue;
		}
		// Preferir lo que está más centrado y más cerca.
		const float Score = Alignment - ToCandidate.Size2D() / (InteractDistance * 4.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	if (Best)
	{
		UE_LOG(LogZSC, Log, TEXT("%s: interactúa con %s (cercano)."), *GetNameSafe(this), *GetNameSafe(Best));
		IZSCInteractable::Execute_Interact(Best, this);
		return;
	}
	UE_LOG(LogZSC, Log, TEXT("%s: nada con qué interactuar (%d objetos cerca)."), *GetNameSafe(this), Overlaps.Num());
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const AActor* Candidate = Overlap.GetActor();
		if (Candidate && Candidate->Implements<UZSCInteractable>())
		{
			UE_LOG(LogZSC, Log, TEXT("  %s fuera del ángulo de visión."), *GetNameSafe(Candidate));
		}
	}
}

float AZSCCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || bInvulnerable)
	{
		return 0.f;
	}
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Applied <= 0.f)
	{
		return 0.f;
	}

	// ¿De dónde viene el golpe? Por defecto, de frente.
	bool bFromFront = true;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
		// ShotDirection apunta en la dirección del golpe: si va hacia delante, viene de la espalda.
		bFromFront = FVector::DotProduct(Point.ShotDirection.GetSafeNormal2D(), GetActorForwardVector()) <= 0.f;
	}
	else if (DamageCauser && DamageCauser != this)
	{
		const FVector ToCauser = (DamageCauser->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		bFromFront = FVector::DotProduct(ToCauser, GetActorForwardVector()) >= 0.f;
	}

	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->PlayAt(this, EZSCSound::PlayerHit, GetActorLocation(), 0.9f, FMath::FRandRange(0.9f, 1.1f));
	}

	// Un golpe interrumpe el uso de un objeto (botiquín, comida...).
	Inventory->CancelUse();
	bLastHitFromFront = bFromFront;
	Survival->ApplyDamage(Applied); // si llega a 0, HandleHealthDepleted -> Die
	UE_LOG(LogZSC, Log, TEXT("%s: recibe %.0f de daño (%s). Salud %.0f/%.0f."), *GetNameSafe(this), Applied,
		bFromFront ? TEXT("frente") : TEXT("espalda"), Survival->GetHealth(), Survival->GetMaxHealth());

	if (bIsDead)
	{
		return Applied;
	}
	if (UZSCAnimInstance* Anim = GetZSCAnimInstance())
	{
		Anim->PlayHitReact(bFromFront);
	}
	return Applied;
}

void AZSCCharacter::Die(bool bFromFront)
{
	bIsDead = true;
	bDiedFromFront = bFromFront;
	bIsAiming = false;
	bIsSprinting = false;
	Weapons->OnOwnerDied();
	Inventory->OnOwnerDied();
	Survival->SetSprinting(false);

	if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
	{
		Anim->StopAllMontages(0.1f);
	}

	// Sin movimiento ni entrada; la cámara sigue mostrando al personaje.
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		DisableInput(PC);
	}

	// Tras el inicio de la animación de muerte, el cuerpo cae con física.
	FTimerHandle RagdollTimer;
	GetWorldTimerManager().SetTimer(RagdollTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { ZSC::StartRagdoll(GetMesh()); }),
		ZSC::RagdollDelay, false);
	UE_LOG(LogZSC, Log, TEXT("%s: ha muerto (%s)."), *GetNameSafe(this), bFromFront ? TEXT("golpe de frente") : TEXT("golpe por la espalda"));
}

float AZSCCharacter::GetHealth() const
{
	return Survival ? Survival->GetHealth() : 0.f;
}

void AZSCCharacter::HandleHealthDepleted()
{
	if (!bIsDead)
	{
		Die(bLastHitFromFront);
	}
}

void AZSCCharacter::TryJump()
{
	if (bIsDead || Inventory->IsUsingItem())
	{
		return;
	}
	// Solo cuesta resistencia si de verdad puede saltar (en el suelo).
	if (CanJump() && !Survival->TrySpendStamina(JumpStaminaCost))
	{
		UE_LOG(LogZSC, Log, TEXT("%s: sin resistencia para saltar."), *GetNameSafe(this));
		return;
	}
	Jump();
}

void AZSCCharacter::UseItem()
{
	if (bIsDead)
	{
		return;
	}
	if (Inventory->UseSelected())
	{
		// Usar un objeto: guarda el arma, deja de correr/apuntar y cancela la recarga.
		Weapons->CancelReload();
		bIsSprinting = false;
		StopAim();
		WeaponRaisedUntil = -1000.0;
		UpdateMaxWalkSpeed();
	}
}

void AZSCCharacter::NextItem()
{
	if (!bIsDead) { Inventory->CycleSelection(1); }
}

void AZSCCharacter::PrevItem()
{
	if (!bIsDead) { Inventory->CycleSelection(-1); }
}

void AZSCCharacter::GiveItem()
{
	if (bIsDead)
	{
		return;
	}
	AZSCCharacter* Mate = FindNearestTeammate(GiveItemDistance);
	if (!Mate)
	{
		Inventory->Notify(TEXT("No hay ningún compañero cerca"));
		return;
	}
	Inventory->GiveSelectedTo(Mate->GetInventoryComponent());
}

AZSCCharacter* AZSCCharacter::FindNearestTeammate(float MaxDistance) const
{
	AZSCCharacter* Best = nullptr;
	float BestDist = MaxDistance;
	for (TActorIterator<AZSCCharacter> It(GetWorld()); It; ++It)
	{
		AZSCCharacter* Other = *It;
		if (Other == this || Other->IsDead())
		{
			continue;
		}
		const float Dist = FVector::Dist(Other->GetActorLocation(), GetActorLocation());
		if (Dist <= BestDist)
		{
			BestDist = Dist;
			Best = Other;
		}
	}
	return Best;
}

void AZSCCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Aspecto del personaje elegido por este jugador en el menú.
	const APlayerController* PC = Cast<APlayerController>(NewController);
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	PlayerNumber = UGameplayStatics::GetPlayerControllerID(const_cast<APlayerController*>(PC)) + 1;
	const UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this);
	ProfileIndex = GameInstance ? GameInstance->GetCharacterChoice(PlayerNumber) : PlayerNumber - 1;
	ZSCProfiles::ApplyToMesh(GetMesh(), ProfileIndex);
	UE_LOG(LogZSC, Log, TEXT("%s: Jugador %d juega con %s."), *GetNameSafe(this), PlayerNumber, ZSCProfiles::Get(ProfileIndex).Name);
}

FString AZSCCharacter::GetCharacterName() const
{
	return ZSCProfiles::Get(ProfileIndex).Name;
}

void AZSCCharacter::UpdateFootsteps(float DeltaSeconds)
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	const float Speed = GetVelocity().Size2D();
	if (bIsDead || Movement->IsFalling() || Speed < 60.f)
	{
		StepDistance = FMath::Min(StepDistance, 60.f);
		return;
	}
	StepDistance += Speed * DeltaSeconds;
	const float Stride = bIsCrouched ? 105.f : (Speed > WalkSpeed + 20.f ? 185.f : 140.f);
	if (StepDistance < Stride)
	{
		return;
	}
	StepDistance = 0.f;
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		const float Volume = bIsCrouched ? 0.2f : (Speed > WalkSpeed + 20.f ? 0.75f : 0.45f);
		Audio->PlayAt(this, EZSCSound::Footstep, GetActorLocation() - FVector(0.f, 0.f, 90.f), Volume, FMath::FRandRange(0.9f, 1.1f));
	}
}

void AZSCCharacter::UpdateFlashlight()
{
	const AZSCEnvironment* Environment = AZSCEnvironment::Get(this);
	const bool bOn = !bIsDead && Environment && Environment->GetNightFactor() > 0.45f;
	if (Flashlight->IsVisible() != bOn)
	{
		Flashlight->SetVisibility(bOn);
	}
	if (bOn && Controller)
	{
		FRotator Aim = Controller->GetControlRotation();
		Aim.Pitch = FMath::ClampAngle(Aim.Pitch, -40.f, 25.f) - 6.f;
		Flashlight->SetWorldRotation(Aim);
	}
}
