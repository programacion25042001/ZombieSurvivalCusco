// Zombie Survival Cusco - controlador de jugador.

#include "ZSCPlayerController.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCPlayerCameraManager.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "ZSCZombie.h"
#include "ZSCCharacter.h"
#include "ZSCWeaponComponent.h"
#include "ZSCSurvivalComponent.h"
#include "ZSCInventoryComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "NavigationSystem.h"
#include "ZSCCuscoBuilder.h"
#include "ZSCMissionDirector.h"
#include "ZSCEnvironment.h"
#include "ZSCGameInstance.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCPerformanceSubsystem.h"
#include "Kismet/KismetSystemLibrary.h"

AZSCPlayerController::AZSCPlayerController()
{
	PlayerCameraManagerClass = AZSCPlayerCameraManager::StaticClass();

	// Contextos por defecto: movimiento/salto/mirar (plantilla de Epic), correr/agacharse y
	// apuntar/disparar/recargar/interactuar (proyecto).
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCDefault(TEXT("/Game/Input/IMC_Default.IMC_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCMouseLook(TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCMovement(TEXT("/Game/ZombieSurvivalCusco/Input/IMC_ZSC_Movement.IMC_ZSC_Movement"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCCombat(TEXT("/Game/ZombieSurvivalCusco/Input/IMC_ZSC_Combat.IMC_ZSC_Combat"));
	for (UInputMappingContext* Context : { IMCDefault.Object, IMCMouseLook.Object, IMCMovement.Object, IMCCombat.Object })
	{
		if (Context)
		{
			DefaultMappingContexts.Add(Context);
		}
	}
}

void AZSCPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!IsLocalPlayerController())
	{
		return;
	}

	// Menú de pausa: estas teclas funcionan también con el juego en pausa y no
	// consumen la entrada (las de movimiento siguen llegando al personaje).
	auto Bind = [this](const FKey& Key, void (AZSCPlayerController::*Func)())
	{
		FInputKeyBinding& Binding = InputComponent->BindKey(Key, IE_Pressed, this, Func);
		Binding.bExecuteWhenPaused = true;
		Binding.bConsumeInput = false;
	};
	Bind(EKeys::Escape, &AZSCPlayerController::TogglePauseMenu);
	Bind(EKeys::Gamepad_Special_Right, &AZSCPlayerController::TogglePauseMenu);
	for (const FKey& Key : { EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up })
	{
		Bind(Key, &AZSCPlayerController::PauseUp);
	}
	for (const FKey& Key : { EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down })
	{
		Bind(Key, &AZSCPlayerController::PauseDown);
	}
	for (const FKey& Key : { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom })
	{
		Bind(Key, &AZSCPlayerController::PauseAccept);
	}
	for (const FKey& Key : { EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right })
	{
		Bind(Key, &AZSCPlayerController::PauseBack);
	}
	Bind(EKeys::LeftMouseButton, &AZSCPlayerController::PauseClick);

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		UE_LOG(LogZSC, Error, TEXT("%s: no hay subsistema de Enhanced Input para este jugador."), *GetNameSafe(this));
		return;
	}

	for (UInputMappingContext* Context : DefaultMappingContexts)
	{
		if (Context)
		{
			Subsystem->AddMappingContext(Context, 0);
		}
	}
}

void AZSCPlayerController::ZSCDanio(float Cantidad, int32 Jugador, int32 Espalda, float Retraso)
{
	if (Retraso > 0.f)
	{
		// Prueba: daño diferido (por ejemplo, para interrumpir el uso de un botiquín).
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Cantidad, Jugador, Espalda]()
		{
			ZSCDanio(Cantidad, Jugador, Espalda, 0.f);
		}), Retraso, false);
		return;
	}
	APawn* Target = UGameplayStatics::GetPlayerPawn(this, Jugador - 1);
	if (!Target)
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCDanio: no hay personaje para el jugador %d."), Jugador);
		return;
	}
	// Golpe con dirección: hacia atrás del personaje (de frente) o hacia delante (por la espalda).
	const FVector Forward = Target->GetActorForwardVector();
	const FVector ShotDirection = Espalda != 0 ? Forward : -Forward;
	FHitResult Hit;
	UGameplayStatics::ApplyPointDamage(Target, Cantidad, ShotDirection, Hit, this, this, UDamageType::StaticClass());
}

void AZSCPlayerController::ZSCReaparecer(int32 Jugador)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, Jugador - 1);
	AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	if (!PC || !GameMode)
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCReaparecer: no existe el jugador %d."), Jugador);
		return;
	}
	if (APawn* PreviousPawn = PC->GetPawn())
	{
		PC->UnPossess();
		PreviousPawn->Destroy();
	}
	GameMode->RestartPlayer(PC);
	UE_LOG(LogZSC, Log, TEXT("Jugador %d reaparece."), Jugador);
}

void AZSCPlayerController::ZSCDanioZombis(float Cantidad, float Radio)
{
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}
	int32 Hits = 0;
	for (TActorIterator<AZSCZombie> It(GetWorld()); It; ++It)
	{
		AZSCZombie* Zombie = *It;
		if (Zombie->IsDead() || FVector::Dist(Zombie->GetActorLocation(), PlayerPawn->GetActorLocation()) > Radio)
		{
			continue;
		}
		const FVector Direction = (Zombie->GetActorLocation() - PlayerPawn->GetActorLocation()).GetSafeNormal2D();
		FHitResult Hit;
		UGameplayStatics::ApplyPointDamage(Zombie, Cantidad, Direction, Hit, UGameplayStatics::GetPlayerController(this, 0), const_cast<APawn*>(PlayerPawn), UDamageType::StaticClass());
		++Hits;
	}
	UE_LOG(LogZSC, Log, TEXT("ZSCDanioZombis: %d zombi(s) dañados."), Hits);
}

void AZSCPlayerController::ZSCZombi(int32 Tipo, float Distancia)
{
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return;
	}
	const EZSCZombieType Type = static_cast<EZSCZombieType>(FMath::Clamp(Tipo, 0, 3));
	FVector Location = PlayerPawn->GetActorLocation() + PlayerPawn->GetActorForwardVector() * Distancia;
	if (const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation Projected;
		if (Nav->ProjectPointToNavigation(Location, Projected, FVector(500.f, 500.f, 500.f)))
		{
			Location = Projected.Location;
		}
	}
	Location.Z += 100.f * FZSCZombieStats::ForType(Type).Scale;
	const FTransform SpawnTransform(FRotator(0.f, (PlayerPawn->GetActorLocation() - Location).Rotation().Yaw, 0.f), Location);
	AZSCZombie* Zombie = GetWorld()->SpawnActorDeferred<AZSCZombie>(AZSCZombie::StaticClass(), SpawnTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Zombie)
	{
		Zombie->SetZombieType(Type);
		UGameplayStatics::FinishSpawningActor(Zombie, SpawnTransform);
	}
}

void AZSCPlayerController::ZSCArma(int32 Tipo, int32 Jugador)
{
	const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1));
	if (!Target || Tipo < 0 || Tipo >= ZSC::NumWeaponTypes)
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCArma: jugador %d o tipo %d no válido (0 pistola, 1 escopeta, 2 rifle)."), Jugador, Tipo);
		return;
	}
	const EZSCWeaponType Type = static_cast<EZSCWeaponType>(Tipo);
	Target->GetWeaponComponent()->GiveWeapon(Type);
	Target->GetWeaponComponent()->EquipWeapon(Type);
}

void AZSCPlayerController::ZSCMunicion(int32 Cantidad, int32 Jugador)
{
	const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1));
	if (!Target)
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCMunicion: no hay personaje para el jugador %d."), Jugador);
		return;
	}
	for (int32 Index = 0; Index < ZSC::NumWeaponTypes; ++Index)
	{
		Target->GetWeaponComponent()->AddAmmo(static_cast<EZSCWeaponType>(Index), Cantidad);
	}
}

void AZSCPlayerController::ZSCApuntar(int32 Activar, int32 Jugador)
{
	if (AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1)))
	{
		Target->SetAiming(Activar != 0);
	}
}

void AZSCPlayerController::ZSCAjustarArma(FName Hueso, float X, float Y, float Z, float Pitch, float Yaw, float Roll, int32 Jugador)
{
	if (const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1)))
	{
		Target->GetWeaponComponent()->SetHandAttachment(Hueso, FTransform(FRotator(Pitch, Yaw, Roll), FVector(X, Y, Z)));
		UE_LOG(LogZSC, Log, TEXT("ZSCAjustarArma: %s (%.1f %.1f %.1f) (%.0f %.0f %.0f)"), *Hueso.ToString(), X, Y, Z, Pitch, Yaw, Roll);
	}
}

void AZSCPlayerController::ZSCCamara(float Yaw, float Pitch, int32 Jugador)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, Jugador - 1))
	{
		PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
	}
}

void AZSCPlayerController::ZSCDios(int32 Activar, int32 Jugador)
{
	if (AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1)))
	{
		Target->SetInvulnerable(Activar != 0);
		UE_LOG(LogZSC, Log, TEXT("ZSCDios: jugador %d %s."), Jugador, Activar != 0 ? TEXT("invulnerable") : TEXT("normal"));
	}
}

void AZSCPlayerController::ZSCIr(int32 Lugar, int32 Jugador)
{
	static const struct { const TCHAR* Name; float X; float Y; float Yaw; } Places[] = {
		{ TEXT("Plaza de Armas"), -2000.f, 0.f, 0.f },
		{ TEXT("Catedral"), 7400.f, -300.f, 0.f },
		{ TEXT("Hatun Rumiyoq"), 6000.f, 5400.f, 0.f },
		{ TEXT("Calle Suecia"), 4600.f, -5600.f, -90.f },
		{ TEXT("Mirador de San Cristóbal"), 6000.f, -12000.f, 90.f },
		{ TEXT("Sacsayhuamán"), 0.f, -18800.f, -90.f },
		{ TEXT("Mercado"), -10000.f, 5600.f, 90.f },
		{ TEXT("Almacén"), -11000.f, -5700.f, 90.f },
		{ TEXT("Botica"), 3000.f, 9900.f, 0.f },
		{ TEXT("Calle Loreto"), -2200.f, 6800.f, 90.f },
	};
	APawn* Target = UGameplayStatics::GetPlayerPawn(this, Jugador - 1);
	if (!Target || Lugar < 0 || Lugar >= int32(UE_ARRAY_COUNT(Places)))
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCIr: jugador %d o lugar %d no válido."), Jugador, Lugar);
		return;
	}
	const auto& P = Places[Lugar];
	const FVector Location(P.X, P.Y, AZSCCuscoBuilder::GroundZ(P.X, P.Y) + 120.f);
	Target->TeleportTo(Location, FRotator(0.f, P.Yaw, 0.f));
	if (AController* C = Target->GetController())
	{
		C->SetControlRotation(FRotator(0.f, P.Yaw, 0.f));
	}
	UE_LOG(LogZSC, Log, TEXT("ZSCIr: jugador %d en %s."), Jugador, P.Name);
}

void AZSCPlayerController::ZSCMision(int32 Numero)
{
	if (AZSCMissionDirector* Director = AZSCMissionDirector::Get(this))
	{
		Director->DebugStartMission(Numero - 1);
	}
	else
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCMision: este mapa no tiene director de misiones."));
	}
}

void AZSCPlayerController::ZSCCumplir()
{
	if (AZSCMissionDirector* Director = AZSCMissionDirector::Get(this))
	{
		Director->DebugCompleteObjective();
	}
}

void AZSCPlayerController::ZSCObjeto(int32 Tipo, int32 Cantidad, int32 Jugador)
{
	const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1));
	if (!Target || Tipo < 0 || Tipo >= ZSC::NumItemTypes)
	{
		UE_LOG(LogZSC, Warning, TEXT("ZSCObjeto: jugador %d o tipo %d no válido (0-%d)."), Jugador, Tipo, ZSC::NumItemTypes - 1);
		return;
	}
	const EZSCItemType Type = static_cast<EZSCItemType>(Tipo);
	const int32 Added = Target->GetInventoryComponent()->AddItem(Type, Cantidad);
	UE_LOG(LogZSC, Log, TEXT("ZSCObjeto: jugador %d recibe %d %s."), Jugador, Added, ZSC::GetItemInfo(Type).Name);
}

void AZSCPlayerController::ZSCEstado(float Salud, float Resistencia, float Hambre, float Sed, int32 Jugador)
{
	if (const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1)))
	{
		UZSCSurvivalComponent* Survival = Target->GetSurvivalComponent();
		Survival->SetValues(Salud, Resistencia, Hambre, Sed);
		UE_LOG(LogZSC, Log, TEXT("ZSCEstado: jugador %d salud %.0f, resistencia %.0f, hambre %.0f, sed %.0f."), Jugador,
			Survival->GetHealth(), Survival->GetStamina(), Survival->GetHunger(), Survival->GetThirst());
	}
}

void AZSCPlayerController::ZSCNecesidades(float Escala)
{
	for (TActorIterator<AZSCCharacter> It(GetWorld()); It; ++It)
	{
		It->GetSurvivalComponent()->SetNeedsTimeScale(Escala);
	}
	UE_LOG(LogZSC, Log, TEXT("ZSCNecesidades: hambre y sed x%.1f."), Escala);
}

void AZSCPlayerController::ZSCUsar(int32 Tipo, int32 Jugador)
{
	const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1));
	if (Target && Tipo >= 0 && Tipo < ZSC::NumItemTypes)
	{
		Target->GetInventoryComponent()->UseItem(static_cast<EZSCItemType>(Tipo));
	}
}

void AZSCPlayerController::ZSCDar(int32 Jugador)
{
	const AZSCCharacter* Target = Cast<AZSCCharacter>(UGameplayStatics::GetPlayerPawn(this, Jugador - 1));
	if (!Target)
	{
		return;
	}
	AZSCCharacter* Mate = Target->FindNearestTeammate(1000000.f);
	if (!Mate || !Target->GetInventoryComponent()->GiveSelectedTo(Mate->GetInventoryComponent()))
	{
		UE_LOG(LogZSC, Log, TEXT("ZSCDar: el jugador %d no pudo dar nada."), Jugador);
	}
}

// ---------- Menú de pausa ----------

const TArray<FString>& AZSCPlayerController::GetPauseItems()
{
	static const TArray<FString> Items = {
		TEXT("Continuar"), TEXT("Reiniciar misión"), TEXT("Controles"), TEXT("Menú principal"), TEXT("Salir del juego") };
	return Items;
}

void AZSCPlayerController::TogglePauseMenu()
{
	if (bPauseMenuOpen)
	{
		ClosePauseMenu();
		return;
	}
	// Solo un jugador abre el menú a la vez.
	for (int32 Index = 0; Index < UGameplayStatics::GetNumPlayerControllers(this); ++Index)
	{
		const AZSCPlayerController* Other = Cast<AZSCPlayerController>(UGameplayStatics::GetPlayerController(this, Index));
		if (Other && Other != this && Other->IsPauseMenuOpen())
		{
			return;
		}
	}
	bPauseMenuOpen = true;
	bPauseShowControls = false;
	PauseSelection = 0;
	UGameplayStatics::SetGamePaused(this, true);
	if (GetLocalPlayer() && GetLocalPlayer()->GetControllerId() == 0)
	{
		bShowMouseCursor = true;
		SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	}
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->Play2D(this, EZSCSound::UIAccept);
	}
	UE_LOG(LogZSC, Log, TEXT("%s: pausa."), *GetNameSafe(this));
}

void AZSCPlayerController::ClosePauseMenu()
{
	bPauseMenuOpen = false;
	bPauseShowControls = false;
	UGameplayStatics::SetGamePaused(this, false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->Play2D(this, EZSCSound::UIBack);
	}
}

void AZSCPlayerController::PauseUp()
{
	if (bPauseMenuOpen && !bPauseShowControls)
	{
		PauseSelection = (PauseSelection + GetPauseItems().Num() - 1) % GetPauseItems().Num();
		if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this)) { Audio->Play2D(this, EZSCSound::UIMove); }
	}
}

void AZSCPlayerController::PauseDown()
{
	if (bPauseMenuOpen && !bPauseShowControls)
	{
		PauseSelection = (PauseSelection + 1) % GetPauseItems().Num();
		if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this)) { Audio->Play2D(this, EZSCSound::UIMove); }
	}
}

void AZSCPlayerController::PauseBack()
{
	if (!bPauseMenuOpen)
	{
		return;
	}
	if (bPauseShowControls)
	{
		bPauseShowControls = false;
		return;
	}
	ClosePauseMenu();
}

void AZSCPlayerController::PauseClick()
{
	if (!bPauseMenuOpen)
	{
		return;
	}
	float X = 0.f, Y = 0.f;
	if (GetMousePosition(X, Y))
	{
		for (int32 Index = 0; Index < PauseItemRects.Num(); ++Index)
		{
			if (PauseItemRects[Index].IsInside(FVector2D(X, Y)))
			{
				PauseSelection = Index;
				PauseAccept();
				return;
			}
		}
	}
}

void AZSCPlayerController::PauseAccept()
{
	if (!bPauseMenuOpen)
	{
		return;
	}
	if (bPauseShowControls)
	{
		bPauseShowControls = false;
		return;
	}
	switch (PauseSelection)
	{
	case 0:
		ClosePauseMenu();
		break;
	case 1:
		ClosePauseMenu();
		if (AZSCMissionDirector* Director = AZSCMissionDirector::Get(this))
		{
			if (!Director->IsCampaignComplete())
			{
				Director->DebugStartMission(Director->GetMissionNumber() - 1);
			}
		}
		break;
	case 2:
		bPauseShowControls = true;
		break;
	case 3:
		bPauseMenuOpen = false;
		if (UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this))
		{
			GameInstance->ReturnToMainMenu();
		}
		break;
	default:
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		break;
	}
}

void AZSCPlayerController::ZSCHora(float Hora)
{
	if (AZSCEnvironment* Environment = AZSCEnvironment::Get(this))
	{
		Environment->DebugSetHour(Hora);
	}
}

void AZSCPlayerController::ZSCLluvia(int32 Activar)
{
	if (AZSCEnvironment* Environment = AZSCEnvironment::Get(this))
	{
		Environment->DebugSetRain(Activar != 0);
	}
}

void AZSCPlayerController::ZSCRendimiento(int32 Activar)
{
	if (UZSCPerformanceSubsystem* Perf = UZSCPerformanceSubsystem::Get(this))
	{
		Perf->SetPeriodicLog(Activar != 0);
	}
}
