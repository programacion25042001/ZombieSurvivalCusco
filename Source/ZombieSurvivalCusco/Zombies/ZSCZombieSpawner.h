// Zombie Survival Cusco - punto de aparición de zombis.
// Se coloca en el mapa (calles, plazas, edificios); mantiene un número máximo de
// zombis vivos a su alrededor, eligiendo el tipo según pesos.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCZombieTypes.h"
#include "ZSCZombieSpawner.generated.h"

class AZSCZombie;
class UBillboardComponent;

USTRUCT(BlueprintType)
struct FZSCZombieSpawnWeight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombi")
	EZSCZombieType Type = EZSCZombieType::Walker;

	/** Probabilidad relativa (0 = no aparece). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zombi", meta = (ClampMin = "0"))
	float Weight = 1.f;
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCZombieSpawner : public AActor
{
	GENERATED_BODY()

public:
	AZSCZombieSpawner();

	/** Genera un zombi del tipo indicado cerca del punto. Devuelve nullptr si no hay sitio. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Zombis")
	AZSCZombie* SpawnZombie(EZSCZombieType Type);

	UFUNCTION(BlueprintPure, Category = "ZSC|Zombis")
	int32 GetAliveCount() const { return Alive.Num(); }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis", meta = (ClampMin = "0"))
	int32 InitialCount = 4;

	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis", meta = (ClampMin = "0"))
	int32 MaxAlive = 6;

	/** Segundos entre reapariciones mientras haya menos de MaxAlive (0 = no reaparecen). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis", meta = (ClampMin = "0"))
	float RespawnInterval = 15.f;

	/** Radio de aparición (cm) sobre la malla de navegación. */
	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis", meta = (ClampMin = "0"))
	float SpawnRadius = 800.f;

	/** No aparecen zombis a menos de esta distancia de un jugador (cm). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis", meta = (ClampMin = "0"))
	float MinDistanceToPlayers = 1200.f;

	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis")
	TArray<FZSCZombieSpawnWeight> TypeWeights;

	UPROPERTY(EditAnywhere, Category = "ZSC|Zombis")
	TSubclassOf<AZSCZombie> ZombieClass;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;
#endif

private:
	UFUNCTION()
	void HandleZombieDied(AZSCZombie* Zombie);

	void SpawnTick();
	void InitialSpawnTick();
	EZSCZombieType PickType() const;
	bool FindSpawnLocation(FVector& OutLocation) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AZSCZombie>> Alive;

	FTimerHandle RespawnTimer;
	FTimerHandle InitialTimer;
	int32 PendingInitial = 0;
	int32 InitialAttemptsLeft = 0;
};
