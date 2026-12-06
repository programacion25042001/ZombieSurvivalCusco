// Zombie Survival Cusco - zombi 3D controlado por la IA (AZSCZombieAIController).
// Prototipo visual: maniquí de Epic teñido y escalado según el tipo; los modelos
// definitivos de zombi se sustituyen después sin cambiar la lógica.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZSCAnimatedPawn.h"
#include "ZSCZombieTypes.h"
#include "ZSCZombie.generated.h"

enum class EZSCSound : uint8;

class UAnimSequenceBase;
class AZSCZombie;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZSCZombieDiedSignature, AZSCZombie*, Zombie);
DECLARE_MULTICAST_DELEGATE_OneParam(FZSCAnyZombieDiedSignature, AZSCZombie*);

UCLASS(config = Game)
class ZOMBIESURVIVALCUSCO_API AZSCZombie : public ACharacter, public IZSCAnimatedPawn
{
	GENERATED_BODY()

public:
	AZSCZombie();

	/** Cambia el tipo y aplica sus valores (salud, velocidad, tamaño, color). Llamar antes de BeginPlay. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Zombi")
	void SetZombieType(EZSCZombieType NewType);

	UFUNCTION(BlueprintPure, Category = "ZSC|Zombi")
	EZSCZombieType GetZombieType() const { return ZombieType; }

	const FZSCZombieStats& GetStats() const { return Stats; }

	UFUNCTION(BlueprintPure, Category = "ZSC|Zombi")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "ZSC|Zombi")
	bool IsBusy() const;

	/** Velocidad de patrulla o de persecución. */
	void SetChasing(bool bChasing);

	/** true mientras persigue a un jugador (la música de tensión lo usa). */
	bool IsChasing() const { return bIsChasing && !bIsDead; }

	/** Empieza un ataque cuerpo a cuerpo contra Target. Devuelve false si no puede atacar ahora. */
	bool TryAttack(AActor* Target);

	/** Grito del Gritón (animación). Devuelve la duración. */
	float PlayScream();

	/** Gira suavemente hacia una posición (al atacar, quieto). */
	void FaceLocation(const FVector& Location, float DeltaSeconds);

	/** Se emite al morir (el generador lleva la cuenta de zombis vivos). */
	UPROPERTY(BlueprintAssignable, Category = "ZSC|Zombi")
	FZSCZombieDiedSignature OnZombieDied;

	/** Se emite al morir cualquier zombi (misiones de eliminar, estadísticas). */
	static FZSCAnyZombieDiedSignature OnAnyZombieDied;

	// IZSCAnimatedPawn
	virtual bool IsDeadForAnim() const override { return bIsDead; }
	virtual bool DiedFromFrontForAnim() const override { return bDiedFromFront; }

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Zombi")
	EZSCZombieType ZombieType = EZSCZombieType::Walker;

	/** Valores actuales (se rellenan desde el tipo). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "ZSC|Zombi")
	FZSCZombieStats Stats;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "ZSC|Zombi")
	float Health = 100.f;

	/** Animaciones de ataque (se elige una al azar). */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Zombi")
	TArray<TObjectPtr<UAnimSequenceBase>> AttackAnims;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Zombi")
	TObjectPtr<UAnimSequenceBase> ScreamAnim;

	/** Momento del golpe dentro de la animación de ataque (0-1). */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Zombi", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackHitFraction = 0.45f;

	/** Segundos que el cuerpo queda en el suelo antes de desaparecer. */
	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Zombi")
	float CorpseLifeSpan = 12.f;

	UPROPERTY(EditDefaultsOnly, Category = "ZSC|Zombi")
	TObjectPtr<USkeletalMesh> TankMesh;

private:
	void ApplyStats();
	void ApplyAppearance();
	void ResolveAttackHit();
	void Die(bool bFromFront);
	/** Gemido de vez en cuando (más a menudo al perseguir). */
	void Groan();
	void PlayVoice(EZSCSound Sound, float Volume) const;
	class UZSCAnimInstance* GetZSCAnimInstance() const;
	/**
	 * Rendimiento (Fase 11): lejos de todos los jugadores y sin perseguir a nadie, el movimiento
	 * y la animación se actualizan menos veces por segundo (10 a más de 30 m, 4 a más de 60 m).
	 */
	void UpdateTickRate();

	bool bIsDead = false;
	bool bIsChasing = false;
	FTimerHandle GroanTimer;
	bool bDiedFromFront = true;
	double BusyUntil = 0.0;
	double NextAttackTime = 0.0;
	TWeakObjectPtr<AActor> AttackTarget;
	FTimerHandle AttackHitTimer;
	FTimerHandle TickRateTimer;
	float CurrentTickInterval = 0.f;
};
