// Zombie Survival Cusco - sonido del juego (Fase 10).
//
// Subsistema de la GameInstance que carga una vez todos los sonidos del proyecto
// (Content/ZombieSurvivalCusco/Audio, generados por síntesis propia) y los reproduce
// con el volumen de su categoría según las opciones del jugador:
//   Efectos (zombis, pasos, golpes, objetos), Música, Ambiente (viento, lluvia, truenos)
//   e Interfaz. El volumen general se aplica al dispositivo de audio.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ZSCAudioSubsystem.generated.h"

class USoundBase;
class USoundAttenuation;
class UAudioComponent;

UENUM()
enum class EZSCSoundCategory : uint8
{
	Effects,
	Music,
	Ambience,
	Interface
};

/** Sonidos del juego. Los que tienen variantes eligen una al azar. */
UENUM()
enum class EZSCSound : uint8
{
	ZombieGroan,
	ZombieAttack,
	ZombieScream,
	ZombieDeath,
	Footstep,
	PlayerHit,
	Pickup,
	UIMove,
	UIAccept,
	UIBack,
	MissionNew,
	MissionComplete,
	MissionFailed,
	Thunder,
	Wind,
	Rain,
	MusicMenu,
	MusicExplore,
	MusicTension,
	Count UMETA(Hidden)
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API UZSCAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UZSCAudioSubsystem* Get(const UObject* WorldContext);

	/** Sonido (una variante al azar si tiene varias). */
	USoundBase* GetSound(EZSCSound Sound) const;
	static EZSCSoundCategory GetCategory(EZSCSound Sound);

	/** Volumen de la categoría (0-1) según las opciones. El volumen general va aparte. */
	float GetCategoryVolume(EZSCSoundCategory Category) const;

	/** Sonido sin posición (interfaz, música corta de misión). */
	void Play2D(const UObject* WorldContext, EZSCSound Sound, float Volume = 1.f, float Pitch = 1.f) const;

	/** Sonido en un punto del mundo, con atenuación por distancia. */
	void PlayAt(const UObject* WorldContext, EZSCSound Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f) const;

	/** Bucle sin posición (música, viento, lluvia). El llamador controla el volumen con SetVolumeMultiplier. */
	UAudioComponent* CreateLoop(UObject* Owner, EZSCSound Sound) const;

	/** Aplica el volumen general guardado al dispositivo de audio. */
	void ApplyMasterVolume(const UObject* WorldContext) const;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> Sounds;

	/** Primer índice y número de variantes de cada sonido dentro de Sounds. */
	TArray<FIntPoint> Ranges;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> WorldAttenuation;
};
