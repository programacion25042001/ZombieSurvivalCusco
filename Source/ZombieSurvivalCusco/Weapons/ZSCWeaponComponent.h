// Zombie Survival Cusco - armas y munición de un jugador.
// Cada personaje tiene su propio componente: armas, cargadores, munición de reserva,
// recarga, dispersión y retroceso son independientes por jugador.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZSCWeaponTypes.h"
#include "ZSCWeaponComponent.generated.h"

class AZSCWeapon;
class ACharacter;
class UZSCAnimInstance;

UCLASS(ClassGroup = (ZSC), meta = (BlueprintSpawnableComponent))
class ZOMBIESURVIVALCUSCO_API UZSCWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZSCWeaponComponent();

	/** Da un arma (si ya la tiene, solo su munición). Devuelve true si cambió algo. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Armas")
	bool GiveWeapon(EZSCWeaponType Type);

	/** Añade munición de reserva (limitada por el máximo del arma). Devuelve la cantidad añadida. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Armas")
	int32 AddAmmo(EZSCWeaponType Type, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "ZSC|Armas")
	bool EquipWeapon(EZSCWeaponType Type);

	/** Siguiente (+1) o anterior (-1) arma que se tenga. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Armas")
	void CycleWeapon(int32 Direction);

	/**
	 * Gatillo. bJustPressed = primer fotograma de la pulsación (las armas semiautomáticas
	 * solo disparan entonces). Devuelve true si salió un disparo.
	 */
	bool HandleTrigger(bool bJustPressed, bool bAiming);

	UFUNCTION(BlueprintCallable, Category = "ZSC|Armas")
	bool StartReload();

	void CancelReload();

	UFUNCTION(BlueprintPure, Category = "ZSC|Armas")
	AZSCWeapon* GetCurrentWeapon() const;

	UFUNCTION(BlueprintPure, Category = "ZSC|Armas")
	bool HasWeapon(EZSCWeaponType Type) const;

	UFUNCTION(BlueprintPure, Category = "ZSC|Armas")
	int32 GetReserveAmmo(EZSCWeaponType Type) const;

	UFUNCTION(BlueprintPure, Category = "ZSC|Armas")
	bool IsReloading() const { return bReloading; }

	/** Cambiando de arma (no se puede disparar). */
	UFUNCTION(BlueprintPure, Category = "ZSC|Armas")
	bool IsEquipping() const;

	/** Dispersión actual en grados (para la mira del HUD). */
	UFUNCTION(BlueprintPure, Category = "ZSC|Armas")
	float GetCurrentSpread(bool bAiming) const;

	/** Arma en la mano (levantada, recargando o cambiando) o en la funda. */
	void SetWeaponInHand(bool bInHand);

	/** Cambia la colocación en la mano de todas las armas (ajuste en juego). */
	void SetHandAttachment(FName Bone, const FTransform& Offset);

	/** Al morir el dueño: se cancela la recarga. */
	void OnOwnerDied();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Armas con las que empieza el jugador (la primera se equipa). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Armas")
	TArray<EZSCWeaponType> StartingWeapons;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Armas")
	TSubclassOf<AZSCWeapon> WeaponClass;

private:
	void FinishReload();
	void ApplyRecoil(const FZSCWeaponStats& Stats);
	void ApplyAnimSet();
	ACharacter* GetCharacter() const;
	UZSCAnimInstance* GetAnimInstance() const;

	/** Un hueco por tipo de arma (nullptr si no se tiene). */
	UPROPERTY(VisibleInstanceOnly, Category = "ZSC|Armas")
	TArray<TObjectPtr<AZSCWeapon>> Weapons;

	UPROPERTY(VisibleInstanceOnly, Category = "ZSC|Armas")
	TArray<int32> ReserveAmmo;

	int32 CurrentIndex = INDEX_NONE;
	bool bReloading = false;
	bool bInHand = false;
	float ExtraSpread = 0.f;
	/** Retroceso vertical acumulado que la cámara recupera al dejar de disparar (grados). */
	float PendingRecoilRecovery = 0.f;
	double LastShotTime = -1000.0;
	double EquipUntil = 0.0;
	FTimerHandle ReloadTimer;
};
