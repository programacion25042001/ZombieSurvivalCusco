// Zombie Survival Cusco - IA de los zombis.
//
// Máquina de estados en C++ que decide cada 0,2 s:
//   Patrullar → (ve a un jugador) Perseguir → (cerca) Atacar
//   Patrullar → (oye un disparo o pasos corriendo) Investigar → Patrullar
//   Perseguir → (no lo ve durante LoseSightTime) Investigar su última posición → Patrullar
// Percepción: vista (cono de 140°) y oído (disparos, carreras, gritos).
// Con varios jugadores elige el más cercano visible, con preferencia por su
// objetivo actual (para no cambiar de víctima a cada paso), y abandona en el acto
// a los jugadores muertos o que ya no están en la partida.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "ZSCZombieAIController.generated.h"

class AZSCZombie;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;

UENUM(BlueprintType)
enum class EZSCZombieState : uint8
{
	Patrol      UMETA(DisplayName = "Patrullar"),
	Investigate UMETA(DisplayName = "Investigar"),
	Chase       UMETA(DisplayName = "Perseguir"),
	Attack      UMETA(DisplayName = "Atacar"),
	Dead        UMETA(DisplayName = "Muerto")
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCZombieAIController : public AAIController
{
	GENERATED_BODY()

public:
	AZSCZombieAIController();

	UFUNCTION(BlueprintPure, Category = "ZSC|IA")
	EZSCZombieState GetZombieState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "ZSC|IA")
	APawn* GetTargetPawn() const { return Target.Get(); }

	/** El zombi recibió daño: si no tenía objetivo, persigue al atacante. */
	void OnDamagedBy(APawn* InstigatorPawn);

	/** Otro zombi (Gritón) avisa de un jugador. */
	void AlertToTarget(APawn* NewTarget);

	void OnZombieDied();

	/** true si el actor es un jugador vivo que sigue en la partida. */
	static bool IsValidTarget(const AActor* Actor);

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandlePerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, Category = "ZSC|IA")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|IA")
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	/** Radio de patrulla alrededor del punto de aparición (cm). */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	float PatrolRadius = 1200.f;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	FVector2D PatrolWaitRange = FVector2D(2.f, 5.f);

	/** Segundos que se queda buscando en el lugar investigado. */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	float InvestigateWaitTime = 4.f;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	float HearingRange = 3000.f;

	/** Gritón: radio en el que avisa a otros zombis y tiempo entre gritos. */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	float ScreamRadius = 3000.f;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	float ScreamCooldown = 20.f;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|IA")
	float DecisionInterval = 0.2f;

private:
	void Think();
	APawn* PickVisibleTarget(bool& bOutCurrentTargetVisible) const;
	void SetTarget(APawn* NewTarget, const TCHAR* Reason);
	void ClearTarget();
	void StartPatrol();
	void StartInvestigate(const FVector& Location, const TCHAR* Reason);
	void ChaseTarget();
	void Scream();
	void SetState(EZSCZombieState NewState);
	float GapTo(const AActor* Other) const;

	EZSCZombieState State = EZSCZombieState::Patrol;
	TWeakObjectPtr<APawn> Target;
	TWeakObjectPtr<AActor> MovingToActor;
	FVector HomeLocation = FVector::ZeroVector;
	FVector LastKnownLocation = FVector::ZeroVector;
	double LastSeenTime = 0.0;
	double NextPatrolMoveTime = 0.0;
	double InvestigateUntil = 0.0;
	double NextScreamTime = 0.0;
	float ThinkAccumulator = 0.f;
};
