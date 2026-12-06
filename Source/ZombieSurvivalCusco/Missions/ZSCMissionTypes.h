// Zombie Survival Cusco - datos de las misiones (Fase 9).
//
// Una misión es una lista de objetivos que se completan en orden. Todos los objetivos
// cuentan el progreso del equipo (cooperativo): cualquier jugador puede avanzar.

#pragma once

#include "CoreMinimal.h"
#include "ZSCItemTypes.h"
#include "ZSCMissionTypes.generated.h"

UENUM(BlueprintType)
enum class EZSCObjectiveType : uint8
{
	/** Llegar a la zona de un marcador (uno o todos los jugadores vivos). */
	Reach    UMETA(DisplayName = "Llegar"),
	/** Interactuar con Count marcadores distintos del grupo Target (buscar, investigar...). */
	Interact UMETA(DisplayName = "Interactuar"),
	/** Entregar Count objetos de tipo Item en el marcador Target (entre todos los jugadores). */
	Deliver  UMETA(DisplayName = "Entregar"),
	/** Encontrar al sobreviviente Survivor y llevarlo a la zona del marcador Target. */
	Escort   UMETA(DisplayName = "Escoltar"),
	/** Resistir Duration segundos en la zona de Target mientras llegan oleadas (Count zombis a la vez). */
	Defend   UMETA(DisplayName = "Defender"),
	/** Eliminar Count zombis. */
	Kill     UMETA(DisplayName = "Eliminar"),
};

USTRUCT(BlueprintType)
struct FZSCObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	EZSCObjectiveType Type = EZSCObjectiveType::Reach;

	/** Texto del objetivo en el HUD (el progreso se añade solo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FString Description;

	/** Id del marcador (Reach, Deliver, Escort, Defend) o del grupo de marcadores (Interact). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FName Target;

	/** Id del sobreviviente (Escort). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FName Survivor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	EZSCItemType Item = EZSCItemType::Food;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Segundos a resistir (Defend). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión", meta = (ClampMin = "0"))
	float Duration = 0.f;

	/** Reach: todos los jugadores vivos deben estar en la zona. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	bool bAllPlayers = false;
};

USTRUCT(BlueprintType)
struct FZSCMission
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FString Title;

	/** Texto que se muestra al empezar la misión. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FString Briefing;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	TArray<FZSCObjective> Objectives;

	/** Marcador donde reaparecen los jugadores caídos durante esta misión. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	FName Checkpoint;

	/** Recompensa para cada jugador vivo al completarla. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión")
	EZSCItemType RewardItem = EZSCItemType::Bandage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Misión", meta = (ClampMin = "0"))
	int32 RewardCount = 0;
};
