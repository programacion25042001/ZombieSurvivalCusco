// Zombie Survival Cusco - director de misiones (Fase 9).
//
// Un único actor por mapa. Lleva la campaña cooperativa del sector: misión y objetivo
// actuales, progreso del equipo, columnas de luz de los marcadores, oleadas al defender,
// reaparición de los jugadores caídos en el punto de control y reinicio de la misión si
// caen todos. El HUD de cada jugador lee su estado (título, objetivo, dirección, avisos).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCMissionTypes.h"
#include "ZSCMissionDirector.generated.h"

class AZSCMissionMarker;
class AZSCSurvivor;
class AZSCZombie;
class AZSCCharacter;
class APlayerController;

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCMissionDirector : public AActor
{
	GENERATED_BODY()

public:
	AZSCMissionDirector();

	/** Director del mundo actual (nullptr si el mapa no tiene misiones). */
	static AZSCMissionDirector* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaSeconds) override;

	/** Campaña del Cusco (datos fijos; público para las pruebas automatizadas). */
	static TArray<FZSCMission> MakeCuscoCampaign();

	// --- Llamadas desde marcadores y sobrevivientes ---
	void HandleMarkerInteraction(AZSCMissionMarker* Marker, APawn* InstigatorPawn);
	void HandleSurvivorRescued(AZSCSurvivor* Survivor);

	// --- Estado para el HUD ---
	bool HasActiveMission() const;
	bool IsCampaignComplete() const { return bCampaignComplete; }
	FString GetMissionTitle() const;
	/** Texto del objetivo actual con su progreso, p. ej. "Entrega comida en el refugio (2/3)". */
	FString GetObjectiveText() const;
	int32 GetMissionNumber() const { return MissionIndex + 1; }
	int32 GetMissionCount() const { return Missions.Num(); }
	/** Lugar al que apunta el indicador del HUD (el más cercano a From si hay varios). */
	bool GetObjectiveLocation(const FVector& From, FVector& OutLocation) const;
	/** Aviso grande (misión nueva, completada, fallida, pistas) y su antigüedad en segundos. */
	const FString& GetBanner() const { return Banner; }
	const FString& GetBannerSubtitle() const { return BannerSubtitle; }
	float GetBannerAge() const;
	float GetBannerDuration() const { return BannerDuration; }
	/** Segundos que faltan para que reaparezca el jugador (-1 si no está esperando). */
	float GetRespawnRemaining(const APlayerController* PC) const;

	// --- Pruebas (comandos de consola) ---
	void DebugStartMission(int32 Index);
	void DebugCompleteObjective();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Campaña del sector. Se rellena con la del centro del Cusco si está vacía. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misiones")
	TArray<FZSCMission> Missions;

	/** Segundos que espera un jugador caído antes de reaparecer (si su compañero sigue vivo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misiones", meta = (ClampMin = "1"))
	float RespawnDelay = 15.f;

	/** Segundos entre zombis de las oleadas al defender. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misiones", meta = (ClampMin = "0.5"))
	float WaveSpawnInterval = 4.f;

	/** Pausa entre misiones (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misiones", meta = (ClampMin = "0"))
	float MissionGap = 5.f;

private:
	void StartMission(int32 Index);
	void StartObjective(int32 Index);
	void CompleteObjective();
	void CompleteMission();
	void FailMission();
	void UpdateObjective(float DeltaSeconds);
	void UpdateHighlights();
	void UpdatePlayers();
	void RespawnPlayer(APlayerController* PC);
	void ShowBanner(const FString& Title, const FString& Subtitle, float Duration = 5.f);
	void NotifyAll(const FString& Message);

	const FZSCObjective* GetObjective() const;
	AZSCMissionMarker* FindMarker(FName Id) const;
	AZSCSurvivor* FindSurvivor(FName Id) const;
	TArray<AZSCCharacter*> GetAlivePlayers() const;
	int32 GetTeamItemCount(EZSCItemType Type) const;
	void HandleAnyZombieDied(AZSCZombie* Zombie);

	static TWeakObjectPtr<AZSCMissionDirector> Instance;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AZSCMissionMarker>> Markers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AZSCSurvivor>> Survivors;

	TArray<TWeakObjectPtr<AZSCZombie>> WaveZombies;
	TMap<TWeakObjectPtr<APlayerController>, float> DeadSince;

	int32 MissionIndex = INDEX_NONE;
	int32 ObjectiveIndex = INDEX_NONE;
	int32 Progress = 0;
	float ObjectiveTimer = 0.f;
	float WaveTimer = 0.f;
	/** > 0: esperando para empezar la misión MissionIndex (pausa entre misiones o reinicio). */
	float PendingStartTime = -1.f;
	bool bCampaignComplete = false;

	FString Banner;
	FString BannerSubtitle;
	float BannerTime = -100.f;
	float BannerDuration = 5.f;

	FDelegateHandle ZombieDiedHandle;
};
