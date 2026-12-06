// Zombie Survival Cusco - ambientación de la partida (Fase 10).
//
// Un actor por mapa de juego (lo crea el GameMode si el mapa no tiene uno):
//  - Ciclo de día y noche: mueve el sol (el cielo de SkyAtmosphere cambia solo), enciende
//    una luz de luna, oscurece la luz del cielo, espesa la niebla y ajusta la exposición.
//  - Clima: alterna tiempo seco y lluvia; con lluvia fuerte hay truenos y relámpagos.
//    La lluvia es una caja de gotas (instancias con un material que las hace caer en la GPU)
//    que sigue a la cámara de cada jugador y se oculta bajo techo.
//  - Sonido ambiente (viento, lluvia) y música por capas: exploración y tensión cuando
//    hay zombis persiguiendo a un jugador cerca.
// Respeta las opciones del jugador (ciclo día/noche y clima activables).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCEnvironment.generated.h"

class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class APostProcessVolume;
class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UAudioComponent;

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCEnvironment : public AActor
{
	GENERATED_BODY()

public:
	AZSCEnvironment();

	/** Ambientación del mundo actual (nullptr si no hay). */
	static AZSCEnvironment* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaSeconds) override;

	/** Hora del día (0-24). */
	float GetHour() const { return Hour; }
	/** 0 de día, 1 de noche cerrada. */
	float GetNightFactor() const { return NightFactor; }
	/** Intensidad de la lluvia (0-1). */
	float GetRainAmount() const { return Rain; }
	/** 0-1: música de tensión (zombis persiguiendo cerca). */
	float GetTension() const { return Tension; }

	// --- Pruebas ---
	void DebugSetHour(float NewHour);
	void DebugSetRain(bool bRain);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Minutos reales que dura un día completo (24 h de juego). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Ambiente", meta = (ClampMin = "1"))
	float DayLengthMinutes = 24.f;

	/** Hora al empezar la partida (y fija si el ciclo está desactivado). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Ambiente", meta = (ClampMin = "0", ClampMax = "24"))
	float StartHour = 16.5f;

	/** Probabilidad de que el siguiente periodo sea lluvioso. */
	UPROPERTY(EditAnywhere, Category = "ZSC|Ambiente", meta = (ClampMin = "0", ClampMax = "1"))
	float RainChance = 0.45f;

	/** Duración de cada periodo de clima (segundos, mínimo y máximo). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Ambiente")
	FVector2D WeatherPeriod = FVector2D(90.f, 240.f);

	/** Gotas por jugador. */
	UPROPERTY(EditAnywhere, Category = "ZSC|Ambiente", meta = (ClampMin = "0"))
	int32 RainDrops = 2500;

	/** Iluminancia de la luna (lux). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Ambiente", meta = (ClampMin = "0"))
	float MoonIlluminance = 0.4f;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Ambiente")
	TObjectPtr<UDirectionalLightComponent> Moon;

private:
	void FindSceneActors();
	void UpdateSky();
	void UpdateWeather(float DeltaSeconds);
	void UpdateRain();
	void UpdateTension(float DeltaSeconds);
	void UpdateAudio();
	void StartThunder();
	UInstancedStaticMeshComponent* CreateRainBox();

	static TWeakObjectPtr<AZSCEnvironment> Instance;

	TWeakObjectPtr<ADirectionalLight> Sun;
	TWeakObjectPtr<ASkyLight> SkyLight;
	TWeakObjectPtr<AExponentialHeightFog> Fog;
	TWeakObjectPtr<APostProcessVolume> PostProcess;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> RainBoxes;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RainMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WindLoop;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RainLoop;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicExplore;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicTension;

	// Valores originales del mapa (de día y sin lluvia).
	float SunIntensity = 10.f;
	float SkyIntensity = 1.f;
	float FogDensity = 0.02f;
	FLinearColor FogColor = FLinearColor(0.45f, 0.55f, 0.7f);
	float ExposureMin = 0.6f;
	float ExposureMax = 2.6f;

	float Hour = 16.5f;
	float NightFactor = 0.f;
	float SunElevation = 30.f;
	float Rain = 0.f;
	float RainTarget = 0.f;
	float WeatherTimer = 0.f;
	float Tension = 0.f;
	float TensionTarget = 0.f;
	float TensionCheckTimer = 0.f;
	float ThunderTimer = 20.f;
	float FlashTime = -100.f;
	float ShelterCheckTimer = 0.f;
	/** Fracción de jugadores bajo techo (atenúa el sonido de la lluvia). */
	float ShelteredFraction = 0.f;
	TArray<bool> Sheltered;
	bool bDayNight = true;
	bool bWeather = true;
	FTimerHandle ThunderSoundTimer;
};
