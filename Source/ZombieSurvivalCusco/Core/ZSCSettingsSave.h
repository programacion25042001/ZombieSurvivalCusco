// Zombie Survival Cusco - opciones del jugador guardadas en disco (Fase 10).
// Se guardan en Saved/SaveGames/ZSC_Opciones.sav y se cargan al iniciar el juego.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ZSCSettingsSave.generated.h"

UCLASS()
class ZOMBIESURVIVALCUSCO_API UZSCSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* SlotName = TEXT("ZSC_Opciones");

	// --- Sonido (0-1) ---
	UPROPERTY() float MasterVolume = 0.9f;
	UPROPERTY() float MusicVolume = 0.6f;
	UPROPERTY() float EffectsVolume = 1.f;

	// --- Gráficos ---
	/** 0 baja, 1 media, 2 alta, 3 épica (niveles de escalabilidad del motor). */
	UPROPERTY() int32 GraphicsQuality = 1;
	UPROPERTY() bool bFullscreen = false;
	/** Ciclo de día y noche (si no, siempre de tarde). */
	UPROPERTY() bool bDayNightCycle = true;
	/** Lluvia y tormentas. */
	UPROPERTY() bool bWeather = true;
	/** Con 2-4 jugadores: menos resolución interna y posprocesado un nivel más bajo (Fase 11). */
	UPROPERTY() bool bSplitScreenBoost = true;

	// --- Controles ---
	/** Multiplicador de la sensibilidad de la cámara (ratón y mando). */
	UPROPERTY() float LookSensitivity = 1.f;
	UPROPERTY() bool bInvertY = false;

	// --- Partida ---
	/** Jugadores del modo multijugador local (2 a 4). */
	UPROPERTY() int32 LocalPlayers = 2;
	/** false: Jugador 1 con teclado y ratón, resto con mandos. true: todos con mandos. */
	UPROPERTY() bool bGamepadsOnly = false;
	/** Personaje elegido por cada jugador (índice en ZSCCharacterProfiles). */
	UPROPERTY() TArray<int32> CharacterChoice = { 0, 1, 2, 3 };
};
