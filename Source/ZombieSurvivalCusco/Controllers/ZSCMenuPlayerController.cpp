// Zombie Survival Cusco - controlador del menú principal.

#include "ZSCMenuPlayerController.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCCharacterProfiles.h"
#include "ZSCGameInstance.h"
#include "ZSCMenuFigure.h"
#include "ZSCSettingsSave.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	const TCHAR* QualityName(int32 Quality)
	{
		static const TCHAR* Names[] = { TEXT("Baja"), TEXT("Media"), TEXT("Alta"), TEXT("Épica") };
		return Names[FMath::Clamp(Quality, 0, 3)];
	}

	FString Percent(float Value)
	{
		return FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Value * 100.f));
	}

	const TCHAR* YesNo(bool bValue)
	{
		return bValue ? TEXT("Sí") : TEXT("No");
	}
}

AZSCMenuPlayerController::AZSCMenuPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	bShowMouseCursor = true;
}

void AZSCMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("MenuCamara")))
		{
			MenuCamera = *It;
			CameraBaseRotation = It->GetActorRotation();
			SetViewTarget(MenuCamera);
			break;
		}
	}
	for (TActorIterator<AZSCMenuFigure> It(GetWorld()); It; ++It)
	{
		Figures.Add(*It);
	}
	RefreshPreviews();

	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->ApplyMasterVolume(this);
		Music = Audio->CreateLoop(this, EZSCSound::MusicMenu);
	}
	UE_LOG(LogZSC, Log, TEXT("Menú: cámara %s, %d figuras."), MenuCamera ? TEXT("sí") : TEXT("no"), Figures.Num());
}

void AZSCMenuPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	auto Bind = [this](const FKey& Key, void (AZSCMenuPlayerController::*Func)())
	{
		InputComponent->BindKey(Key, IE_Pressed, this, Func);
	};
	for (const FKey& Key : { EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up })
	{
		Bind(Key, &AZSCMenuPlayerController::NavUp);
	}
	for (const FKey& Key : { EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down })
	{
		Bind(Key, &AZSCMenuPlayerController::NavDown);
	}
	for (const FKey& Key : { EKeys::Left, EKeys::A, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left })
	{
		Bind(Key, &AZSCMenuPlayerController::NavLeft);
	}
	for (const FKey& Key : { EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right })
	{
		Bind(Key, &AZSCMenuPlayerController::NavRight);
	}
	for (const FKey& Key : { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom })
	{
		Bind(Key, &AZSCMenuPlayerController::Accept);
	}
	for (const FKey& Key : { EKeys::Escape, EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right })
	{
		Bind(Key, &AZSCMenuPlayerController::Back);
	}
	Bind(EKeys::LeftMouseButton, &AZSCMenuPlayerController::Click);
}

void AZSCMenuPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Cámara: balanceo lento sobre la escena.
	if (MenuCamera)
	{
		const float Time = GetWorld()->GetTimeSeconds();
		MenuCamera->SetActorRotation(CameraBaseRotation + FRotator(0.8f * FMath::Sin(Time * 0.11f), 2.5f * FMath::Sin(Time * 0.15f), 0.f));
	}

	// Ratón: la fila bajo el cursor queda seleccionada cuando se mueve.
	float MouseX = 0.f, MouseY = 0.f;
	if (GetMousePosition(MouseX, MouseY))
	{
		const FVector2D Mouse(MouseX, MouseY);
		if (!Mouse.Equals(LastMouse, 1.f))
		{
			LastMouse = Mouse;
			for (int32 Index = 0; Index < ItemRects.Num(); ++Index)
			{
				if (ItemRects[Index].IsInside(Mouse) && Index != Selected)
				{
					Selected = Index;
					PlayUISound(EZSCSound::UIMove);
				}
			}
		}
	}

	if (Music)
	{
		const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this);
		Music->SetVolumeMultiplier(FMath::Max(0.001f, (Audio ? Audio->GetCategoryVolume(EZSCSoundCategory::Music) : 1.f) * 0.8f));
	}
}

UZSCSettingsSave* AZSCMenuPlayerController::Settings() const
{
	const UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this);
	return GameInstance ? GameInstance->GetSettings() : nullptr;
}

FString AZSCMenuPlayerController::GetScreenTitle() const
{
	switch (Screen)
	{
	case EZSCMenuScreen::Multiplayer: return TEXT("MULTIJUGADOR LOCAL");
	case EZSCMenuScreen::Characters:  return TEXT("SELECCIÓN DE PERSONAJES");
	case EZSCMenuScreen::Settings:    return TEXT("CONFIGURACIÓN");
	case EZSCMenuScreen::Controls:    return TEXT("CONTROLES");
	case EZSCMenuScreen::ConfirmExit: return TEXT("¿SALIR DEL JUEGO?");
	default:                          return FString();
	}
}

int32 AZSCMenuPlayerController::GetShownPreviews() const
{
	const UZSCSettingsSave* S = Settings();
	return Screen == EZSCMenuScreen::Characters && S ? FMath::Clamp(S->LocalPlayers, 2, ZSC::MaxLocalPlayers) : 2;
}

void AZSCMenuPlayerController::BuildItems(TArray<FZSCMenuItem>& Items) const
{
	Items.Reset();
	const UZSCSettingsSave* S = Settings();
	if (!S)
	{
		return;
	}
	switch (Screen)
	{
	case EZSCMenuScreen::Main:
		Items.Add({ TEXT("Nueva partida") });
		Items.Add({ TEXT("Multijugador local") });
		Items.Add({ TEXT("Selección de personajes") });
		Items.Add({ TEXT("Configuración") });
		Items.Add({ TEXT("Controles") });
		Items.Add({ TEXT("Salir") });
		break;
	case EZSCMenuScreen::Multiplayer:
		Items.Add({ TEXT("Jugadores"), FString::FromInt(S->LocalPlayers), true });
		Items.Add({ TEXT("Controles"), S->bGamepadsOnly ? TEXT("Todos con mando") : TEXT("J1 teclado, resto mando"), true });
		Items.Add({ TEXT("Empezar partida") });
		Items.Add({ TEXT("Volver") });
		break;
	case EZSCMenuScreen::Characters:
		for (int32 PlayerNum = 1; PlayerNum <= GetShownPreviews(); ++PlayerNum)
		{
			const int32 Choice = S->CharacterChoice.IsValidIndex(PlayerNum - 1) ? S->CharacterChoice[PlayerNum - 1] : 0;
			Items.Add({ FString::Printf(TEXT("Jugador %d"), PlayerNum), ZSCProfiles::Get(Choice).Name, true });
		}
		Items.Add({ TEXT("Volver") });
		break;
	case EZSCMenuScreen::Settings:
		Items.Add({ TEXT("Volumen general"), Percent(S->MasterVolume), true });
		Items.Add({ TEXT("Música"), Percent(S->MusicVolume), true });
		Items.Add({ TEXT("Efectos"), Percent(S->EffectsVolume), true });
		Items.Add({ TEXT("Calidad gráfica"), QualityName(S->GraphicsQuality), true });
		Items.Add({ TEXT("Pantalla"), S->bFullscreen ? TEXT("Completa") : TEXT("Ventana"), true });
		Items.Add({ TEXT("Optimizar pantalla dividida"), YesNo(S->bSplitScreenBoost), true });
		Items.Add({ TEXT("Sensibilidad de cámara"), FString::Printf(TEXT("%.1f"), S->LookSensitivity), true });
		Items.Add({ TEXT("Invertir eje vertical"), YesNo(S->bInvertY), true });
		Items.Add({ TEXT("Ciclo de día y noche"), YesNo(S->bDayNightCycle), true });
		Items.Add({ TEXT("Lluvia y tormentas"), YesNo(S->bWeather), true });
		Items.Add({ TEXT("Volver") });
		break;
	case EZSCMenuScreen::Controls:
		Items.Add({ TEXT("Volver") });
		break;
	case EZSCMenuScreen::ConfirmExit:
		Items.Add({ TEXT("Sí, salir del juego") });
		Items.Add({ TEXT("No, volver") });
		break;
	}
}

int32 AZSCMenuPlayerController::GetItemCount() const
{
	TArray<FZSCMenuItem> Items;
	BuildItems(Items);
	return Items.Num();
}

void AZSCMenuPlayerController::Navigate(int32 Direction)
{
	const int32 Count = GetItemCount();
	if (Count > 0)
	{
		Selected = (Selected + Direction + Count) % Count;
		PlayUISound(EZSCSound::UIMove);
	}
}

void AZSCMenuPlayerController::Adjust(int32 Direction)
{
	UZSCSettingsSave* S = Settings();
	UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this);
	if (!S || !GameInstance)
	{
		return;
	}
	TArray<FZSCMenuItem> Items;
	BuildItems(Items);
	if (!Items.IsValidIndex(Selected) || !Items[Selected].bAdjustable)
	{
		return;
	}
	auto Step = [Direction](float Value, float Delta, float Min, float Max)
	{
		return FMath::Clamp(FMath::RoundToFloat((Value + Delta * Direction) / Delta) * Delta, Min, Max);
	};

	switch (Screen)
	{
	case EZSCMenuScreen::Multiplayer:
		if (Selected == 0)
		{
			S->LocalPlayers = 2 + (S->LocalPlayers - 2 + Direction + 3) % 3; // 2, 3, 4
		}
		else
		{
			S->bGamepadsOnly = !S->bGamepadsOnly;
		}
		break;
	case EZSCMenuScreen::Characters:
		if (S->CharacterChoice.IsValidIndex(Selected))
		{
			S->CharacterChoice[Selected] = (S->CharacterChoice[Selected] + Direction + ZSCProfiles::Num()) % ZSCProfiles::Num();
			RefreshPreviews();
		}
		break;
	case EZSCMenuScreen::Settings:
		switch (Selected)
		{
		case 0: S->MasterVolume = Step(S->MasterVolume, 0.1f, 0.f, 1.f); GameInstance->ApplySettings(false); break;
		case 1: S->MusicVolume = Step(S->MusicVolume, 0.1f, 0.f, 1.f); break;
		case 2: S->EffectsVolume = Step(S->EffectsVolume, 0.1f, 0.f, 1.f); break;
		case 3: S->GraphicsQuality = (S->GraphicsQuality + Direction + 4) % 4; GameInstance->ApplySettings(false); break;
		case 4: S->bFullscreen = !S->bFullscreen; GameInstance->ApplySettings(true); break;
		case 5: S->bSplitScreenBoost = !S->bSplitScreenBoost; break;
		case 6: S->LookSensitivity = Step(S->LookSensitivity, 0.1f, 0.2f, 3.f); break;
		case 7: S->bInvertY = !S->bInvertY; break;
		case 8: S->bDayNightCycle = !S->bDayNightCycle; break;
		case 9: S->bWeather = !S->bWeather; break;
		default: break;
		}
		break;
	default:
		break;
	}
	PlayUISound(EZSCSound::UIMove);
}

void AZSCMenuPlayerController::Accept()
{
	UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this);
	UZSCSettingsSave* S = Settings();
	if (!GameInstance || !S)
	{
		return;
	}
	TArray<FZSCMenuItem> Items;
	BuildItems(Items);
	if (!Items.IsValidIndex(Selected))
	{
		return;
	}
	if (Items[Selected].bAdjustable)
	{
		Adjust(1);
		return;
	}
	const bool bLast = Selected == Items.Num() - 1;
	PlayUISound(EZSCSound::UIAccept);

	switch (Screen)
	{
	case EZSCMenuScreen::Main:
		switch (Selected)
		{
		case 0: GameInstance->SaveSettings(); GameInstance->StartGame(1); break;
		case 1: OpenScreen(EZSCMenuScreen::Multiplayer, 2); break;
		case 2: OpenScreen(EZSCMenuScreen::Characters); break;
		case 3: OpenScreen(EZSCMenuScreen::Settings); break;
		case 4: OpenScreen(EZSCMenuScreen::Controls); break;
		default: OpenScreen(EZSCMenuScreen::ConfirmExit, 1); break;
		}
		break;
	case EZSCMenuScreen::Multiplayer:
		if (Selected == 2)
		{
			GameInstance->SaveSettings();
			GameInstance->StartGame(S->LocalPlayers);
		}
		else if (bLast)
		{
			Back();
		}
		break;
	case EZSCMenuScreen::ConfirmExit:
		if (Selected == 0)
		{
			UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		}
		else
		{
			Back();
		}
		break;
	default:
		if (bLast)
		{
			Back();
		}
		break;
	}
}

void AZSCMenuPlayerController::Back()
{
	if (Screen == EZSCMenuScreen::Main)
	{
		PlayUISound(EZSCSound::UIBack);
		OpenScreen(EZSCMenuScreen::ConfirmExit, 1);
		ReturnIndex = 5;
		return;
	}
	if (UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this))
	{
		GameInstance->SaveSettings();
	}
	PlayUISound(EZSCSound::UIBack);
	const int32 Return = ReturnIndex;
	OpenScreen(EZSCMenuScreen::Main, Return);
}

void AZSCMenuPlayerController::Click()
{
	for (int32 Index = 0; Index < ItemRects.Num(); ++Index)
	{
		if (ItemRects[Index].IsInside(LastMouse))
		{
			Selected = Index;
			Accept();
			return;
		}
	}
}

void AZSCMenuPlayerController::OpenScreen(EZSCMenuScreen NewScreen, int32 NewSelected)
{
	if (Screen == EZSCMenuScreen::Main)
	{
		ReturnIndex = Selected;
	}
	Screen = NewScreen;
	Selected = NewSelected;
	ItemRects.Reset();
	RefreshPreviews();
}

void AZSCMenuPlayerController::RefreshPreviews()
{
	const UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this);
	const int32 Shown = GetShownPreviews();
	for (AZSCMenuFigure* Figure : Figures)
	{
		const int32 Slot = Figure ? Figure->GetPreviewSlot() : 0;
		if (Slot > 0)
		{
			Figure->SetActorHiddenInGame(Slot > Shown);
			Figure->ShowProfile(GameInstance ? GameInstance->GetCharacterChoice(Slot) : Slot - 1);
		}
	}
}

void AZSCMenuPlayerController::PlayUISound(EZSCSound Sound) const
{
	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->Play2D(this, Sound);
	}
}

void AZSCMenuPlayerController::ZSCMenu(int32 Pantalla)
{
	OpenScreen(static_cast<EZSCMenuScreen>(FMath::Clamp(Pantalla, 0, 5)));
}
