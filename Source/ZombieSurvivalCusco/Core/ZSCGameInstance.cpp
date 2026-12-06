// Zombie Survival Cusco - GameInstance.

#include "ZSCGameInstance.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCSettingsSave.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCLocalPlayersSubsystem.h"
#include "ZSCCharacterProfiles.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameUserSettings.h"
#include "Scalability.h"
#include "Kismet/GameplayStatics.h"

void UZSCGameInstance::Init()
{
	Super::Init();

	Settings = Cast<UZSCSettingsSave>(UGameplayStatics::LoadGameFromSlot(UZSCSettingsSave::SlotName, 0));
	if (!Settings)
	{
		Settings = Cast<UZSCSettingsSave>(UGameplayStatics::CreateSaveGameObject(UZSCSettingsSave::StaticClass()));
		UE_LOG(LogZSC, Log, TEXT("Opciones nuevas (no había archivo guardado)."));
	}
	while (Settings->CharacterChoice.Num() < ZSC::MaxLocalPlayers)
	{
		Settings->CharacterChoice.Add(Settings->CharacterChoice.Num() % ZSCProfiles::Num());
	}
	ApplySettings(false);
	ViewportResizedHandle = FViewport::ViewportResizedEvent.AddUObject(this, &UZSCGameInstance::HandleViewportResized);

	UE_LOG(LogZSC, Log, TEXT("ZSCGameInstance iniciado (jugadores locales máximos previstos: %d, calidad %d)."),
		ZSC::MaxLocalPlayers, Settings->GraphicsQuality);
}

void UZSCGameInstance::Shutdown()
{
	FViewport::ViewportResizedEvent.Remove(ViewportResizedHandle);
	Super::Shutdown();
}

UZSCGameInstance* UZSCGameInstance::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? Cast<UZSCGameInstance>(World->GetGameInstance()) : nullptr;
}

void UZSCGameInstance::SaveSettings()
{
	if (Settings)
	{
		UGameplayStatics::SaveGameToSlot(Settings, UZSCSettingsSave::SlotName, 0);
	}
}

void UZSCGameInstance::ApplySettings(bool bResolution)
{
	if (!Settings)
	{
		return;
	}
	Settings->GraphicsQuality = FMath::Clamp(Settings->GraphicsQuality, 0, 3);
	// Vuelve a la calidad elegida: quita el ajuste de pantalla dividida si estaba activo.
	SplitScreenPlayers = 0;
	GetTimerManager().ClearTimer(SplitScreenRetryTimer);

	if (UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		User->SetOverallScalabilityLevel(Settings->GraphicsQuality);
		if (bResolution)
		{
			User->SetFullscreenMode(Settings->bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
			if (Settings->bFullscreen)
			{
				User->SetScreenResolution(User->GetDesktopResolution());
			}
			User->ApplySettings(false);
		}
		else
		{
			User->ApplyNonResolutionSettings();
		}
	}

	if (const UZSCAudioSubsystem* Audio = GetSubsystem<UZSCAudioSubsystem>())
	{
		Audio->ApplyMasterVolume(GetWorld());
	}
}

float UZSCGameInstance::ComputeSplitScreenPercent(int32 NumPlayers, const FVector2D& ViewportSize, float Ceiling)
{
	// Como mucho 80 % (2 jugadores) o 70 % (3-4) a 1280x720. En pantallas más grandes se baja para no
	// pasar de ese número de píxeles, con un mínimo para que la imagen no se vea borrosa
	// (1080p con 2 jugadores queda en 65 %).
	if (NumPlayers < 2)
	{
		return FMath::Min(100.f, Ceiling);
	}
	const float BasePercent = NumPlayers >= 3 ? 70.f : 80.f;
	const float MinPercent = NumPlayers >= 3 ? 60.f : 65.f;
	const double Pixels = ViewportSize.X * ViewportSize.Y;
	const double ReferencePixels = 1280.0 * 720.0;
	float Percent = BasePercent;
	if (Pixels > ReferencePixels)
	{
		Percent = FMath::Clamp(float(BasePercent * FMath::Sqrt(ReferencePixels / Pixels)), MinPercent, BasePercent);
	}
	return FMath::RoundToFloat(FMath::Min(Percent, Ceiling));
}

void UZSCGameInstance::ApplySplitScreenTuning(int32 NumPlayers)
{
	if (!Settings || NumPlayers < 2 || !Settings->bSplitScreenBoost)
	{
		return;
	}
	if (SplitScreenPlayers == 0)
	{
		// Primera vez en esta partida: la resolución actual es la del nivel de calidad.
		SplitScreenCeiling = Scalability::GetQualityLevels().ResolutionQuality;
	}
	SplitScreenPlayers = NumPlayers;
	FVector2D ViewportSize = FVector2D::ZeroVector;
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(ViewportSize);
	}
	Scalability::FQualityLevels Levels = Scalability::GetQualityLevels();
	Levels.ResolutionQuality = ComputeSplitScreenPercent(NumPlayers, ViewportSize, SplitScreenCeiling);
	Levels.PostProcessQuality = FMath::Max(0, Settings->GraphicsQuality - 1);
	Levels.ReflectionQuality = FMath::Max(0, Settings->GraphicsQuality - 1);
	Scalability::SetQualityLevels(Levels);

	if (ViewportSize.X < 1.0 || ViewportSize.Y < 1.0)
	{
		// Al cargar el mapa la ventana aún no tiene tamaño: se usa el valor base y se
		// vuelve a calcular en cuanto lo tenga.
		GetTimerManager().SetTimer(SplitScreenRetryTimer, FTimerDelegate::CreateWeakLambda(this, [this, NumPlayers]()
		{
			if (SplitScreenPlayers == NumPlayers)
			{
				ApplySplitScreenTuning(NumPlayers);
			}
		}), 0.25f, false);
		return;
	}
	UE_LOG(LogZSC, Log, TEXT("Pantalla dividida (%d jugadores, %.0fx%.0f): resolución interna %.0f %%, posprocesado y reflejos en nivel %d."),
		NumPlayers, ViewportSize.X, ViewportSize.Y, Levels.ResolutionQuality, Levels.PostProcessQuality);
}

void UZSCGameInstance::HandleViewportResized(FViewport* Viewport, uint32 Unused)
{
	if (SplitScreenPlayers < 2 || !GEngine || !GEngine->GameViewport || Viewport != GEngine->GameViewport->Viewport)
	{
		return;
	}
	const FIntPoint Size = Viewport->GetSizeXY();
	const float Percent = ComputeSplitScreenPercent(SplitScreenPlayers, FVector2D(Size.X, Size.Y), SplitScreenCeiling);
	if (Size.X > 0 && Size.Y > 0 && !FMath::IsNearlyEqual(Percent, Scalability::GetQualityLevels().ResolutionQuality))
	{
		ApplySplitScreenTuning(SplitScreenPlayers);
	}
}

int32 UZSCGameInstance::GetCharacterChoice(int32 PlayerIndex) const
{
	const int32 Slot = PlayerIndex - 1;
	return Settings && Settings->CharacterChoice.IsValidIndex(Slot) ? Settings->CharacterChoice[Slot] : FMath::Max(0, Slot);
}

void UZSCGameInstance::StartGame(int32 NumPlayers)
{
	NumPlayers = FMath::Clamp(NumPlayers, 1, ZSC::MaxLocalPlayers);
	// Un solo jugador: mando y teclado controlan al Jugador 1.
	const bool bGamepads = NumPlayers == 1 || (Settings && Settings->bGamepadsOnly);
	const FString Options = FString::Printf(TEXT("Jugadores=%d?Control=%s"), NumPlayers, bGamepads ? TEXT("mandos") : TEXT("teclado"));
	UE_LOG(LogZSC, Log, TEXT("Nueva partida: %s"), *Options);
	UGameplayStatics::OpenLevel(GetWorld(), FName(GameMap), true, Options);
}

void UZSCGameInstance::ReturnToMainMenu()
{
	if (UZSCLocalPlayersSubsystem* PlayersSubsystem = GetSubsystem<UZSCLocalPlayersSubsystem>())
	{
		PlayersSubsystem->SetNumLocalPlayers(1);
	}
	UGameplayStatics::SetGamePaused(GetWorld(), false);
	UGameplayStatics::OpenLevel(GetWorld(), FName(MenuMap));
}
