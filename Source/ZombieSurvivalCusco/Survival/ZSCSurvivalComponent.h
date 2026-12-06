// Zombie Survival Cusco - estado de supervivencia de un jugador:
// salud, resistencia física, hambre y sed. Uno por personaje (independiente por jugador).
//
// - Resistencia: correr y saltar la gastan; se recupera tras un momento sin gastarla.
//   Si se agota, no se puede correr hasta recuperar un mínimo.
// - Hambre y sed bajan con el tiempo (la sed más rápido al correr). Con valores bajos la
//   resistencia se recupera más despacio; a 0 el jugador pierde salud poco a poco.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZSCSurvivalComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FZSCOnHealthDepleted);

UCLASS(ClassGroup = (ZSC), meta = (BlueprintSpawnableComponent))
class ZOMBIESURVIVALCUSCO_API UZSCSurvivalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZSCSurvivalComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Se llama una vez cuando la salud llega a 0 (por daño, hambre o sed). */
	UPROPERTY(BlueprintAssignable, Category = "ZSC|Supervivencia")
	FZSCOnHealthDepleted OnHealthDepleted;

	// --- Salud ---
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") float GetMaxHealth() const { return MaxHealth; }
	/** Resta salud. Devuelve la cantidad aplicada. */
	float ApplyDamage(float Amount);
	/** Suma salud (hasta el máximo). Devuelve la cantidad aplicada. */
	float Heal(float Amount);
	bool IsDepleted() const { return Health <= 0.f; }

	// --- Resistencia ---
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") float GetStamina() const { return Stamina; }
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") float GetMaxStamina() const { return MaxStamina; }
	/** true si hay resistencia para correr (no agotado). */
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") bool CanSprint() const { return !bExhausted && Stamina > 0.f; }
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") bool IsExhausted() const { return bExhausted; }
	/** Gasta resistencia de golpe (saltar). false si no hay suficiente. */
	bool TrySpendStamina(float Amount);
	/** El personaje informa cada frame si está corriendo (gasta resistencia y más sed). */
	void SetSprinting(bool bNewSprinting) { bSprinting = bNewSprinting; }
	void RestoreStamina(float Amount);

	// --- Hambre y sed (100 = saciado, 0 = muriendo de hambre/sed) ---
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") float GetHunger() const { return Hunger; }
	UFUNCTION(BlueprintPure, Category = "ZSC|Supervivencia") float GetThirst() const { return Thirst; }
	void Eat(float Amount) { Hunger = FMath::Clamp(Hunger + Amount, 0.f, 100.f); }
	void Drink(float Amount) { Thirst = FMath::Clamp(Thirst + Amount, 0.f, 100.f); }

	/** Prueba: fija los valores (negativo = no cambiar). */
	void SetValues(float NewHealth, float NewStamina, float NewHunger, float NewThirst);
	/** Prueba: acelera hambre y sed (1 = normal). */
	void SetNeedsTimeScale(float Scale) { NeedsTimeScale = FMath::Max(0.f, Scale); }

	/** Valor bajo de hambre/sed (aviso en el HUD). */
	static constexpr float LowNeedThreshold = 25.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Salud", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Resistencia", meta = (ClampMin = "1"))
	float MaxStamina = 100.f;

	/** Gasto por segundo corriendo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Resistencia", meta = (ClampMin = "0"))
	float SprintStaminaCost = 12.f;

	/** Recuperación por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Resistencia", meta = (ClampMin = "0"))
	float StaminaRegen = 20.f;

	/** Segundos sin gastar antes de recuperar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Resistencia", meta = (ClampMin = "0"))
	float StaminaRegenDelay = 1.2f;

	/** Tras agotarse, resistencia necesaria para volver a correr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Resistencia", meta = (ClampMin = "0"))
	float ExhaustedRecoverAt = 30.f;

	/** Minutos de juego para pasar de saciado a hambre 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Necesidades", meta = (ClampMin = "0.1"))
	float HungerMinutes = 20.f;

	/** Minutos de juego para pasar de hidratado a sed 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Necesidades", meta = (ClampMin = "0.1"))
	float ThirstMinutes = 14.f;

	/** Multiplicador de la sed mientras se corre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Necesidades", meta = (ClampMin = "1"))
	float SprintThirstMultiplier = 2.f;

	/** Salud por segundo que se pierde con hambre 0 (y otra vez con sed 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Supervivencia|Necesidades", meta = (ClampMin = "0"))
	float StarvationDamagePerSecond = 0.5f;

private:
	float Health = 100.f;
	float Stamina = 100.f;
	float Hunger = 100.f;
	float Thirst = 100.f;
	float NeedsTimeScale = 1.f;
	float TimeSinceStaminaUse = 100.f;
	bool bSprinting = false;
	bool bExhausted = false;
	bool bDepletedBroadcast = false;

	void CheckDepleted();
};
