// Zombie Survival Cusco - tipos de arma y sus valores.
// Los valores por defecto de cada tipo se definen aquí (ForType) y se pueden
// ajustar por instancia en un Blueprint hijo de AZSCWeapon.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "ZSCWeaponTypes.generated.h"

UENUM(BlueprintType)
enum class EZSCWeaponType : uint8
{
	Pistol  UMETA(DisplayName = "Pistola"),
	Shotgun UMETA(DisplayName = "Escopeta"),
	Rifle   UMETA(DisplayName = "Rifle de asalto"),
};

namespace ZSC
{
	inline constexpr int32 NumWeaponTypes = 3;

	/** Canal de trazado de los disparos ("Disparo" en DefaultEngine.ini). Las cápsulas lo ignoran y
	 *  las mallas lo bloquean, así los impactos usan el cuerpo físico de cada hueso (cabeza, brazos...). */
	inline constexpr ECollisionChannel ShotChannel = ECC_GameTraceChannel1;
}

USTRUCT(BlueprintType)
struct FZSCWeaponStats
{
	GENERATED_BODY()

	/** Daño por proyectil (la escopeta dispara varios perdigones). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float Damage = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") int32 Pellets = 1;
	/** Multiplicador de daño en la cabeza. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float HeadshotMultiplier = 2.5f;
	/** Segundos entre disparos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float FireInterval = 0.2f;
	/** Automática: dispara mientras se mantiene el gatillo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") bool bAutomatic = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") int32 MagazineSize = 12;
	/** Munición de reserva máxima y con la que se recoge el arma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") int32 MaxReserve = 96;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") int32 StartReserve = 36;
	/** Munición que da una caja de este tipo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") int32 AmmoBoxAmount = 24;
	/** Alcance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float Range = 5000.f;
	/** Dispersión (grados, semiángulo): sin apuntar, apuntando, aumento por disparo, máximo y recuperación por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float SpreadHip = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float SpreadAim = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float SpreadPerShot = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float MaxExtraSpread = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float SpreadRecovery = 6.f;
	/** Retroceso: la cámara sube entre RecoilPitchMin y RecoilPitchMax grados y se desvía ±RecoilYaw. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float RecoilPitchMin = 1.2f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float RecoilPitchMax = 1.8f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float RecoilYaw = 0.6f;
	/** Distancia a la que los zombis oyen el disparo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float NoiseRange = 2500.f;
	/** Empuje a los cuerpos caídos (física). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma") float ImpactImpulse = 3000.f;

	static FZSCWeaponStats ForType(EZSCWeaponType Type)
	{
		FZSCWeaponStats S;
		switch (Type)
		{
		case EZSCWeaponType::Shotgun:
			S.Damage = 14.f; S.Pellets = 8; S.HeadshotMultiplier = 1.5f;
			S.FireInterval = 0.85f; S.bAutomatic = false;
			S.MagazineSize = 6; S.MaxReserve = 36; S.StartReserve = 12; S.AmmoBoxAmount = 8;
			S.Range = 2000.f;
			S.SpreadHip = 6.f; S.SpreadAim = 4.5f; S.SpreadPerShot = 2.f; S.MaxExtraSpread = 3.f; S.SpreadRecovery = 5.f;
			S.RecoilPitchMin = 4.f; S.RecoilPitchMax = 6.f; S.RecoilYaw = 1.5f;
			S.NoiseRange = 4000.f; S.ImpactImpulse = 2000.f;
			break;
		case EZSCWeaponType::Rifle:
			S.Damage = 20.f; S.Pellets = 1; S.HeadshotMultiplier = 2.5f;
			S.FireInterval = 0.1f; S.bAutomatic = true;
			S.MagazineSize = 30; S.MaxReserve = 180; S.StartReserve = 60; S.AmmoBoxAmount = 30;
			S.Range = 8000.f;
			S.SpreadHip = 2.5f; S.SpreadAim = 0.4f; S.SpreadPerShot = 0.45f; S.MaxExtraSpread = 5.f; S.SpreadRecovery = 8.f;
			S.RecoilPitchMin = 0.3f; S.RecoilPitchMax = 0.55f; S.RecoilYaw = 0.3f;
			S.NoiseRange = 3500.f; S.ImpactImpulse = 4000.f;
			break;
		case EZSCWeaponType::Pistol:
		default:
			S.Damage = 25.f; S.Pellets = 1; S.HeadshotMultiplier = 2.5f;
			S.FireInterval = 0.18f; S.bAutomatic = false;
			S.MagazineSize = 12; S.MaxReserve = 96; S.StartReserve = 36; S.AmmoBoxAmount = 24;
			S.Range = 5000.f;
			S.SpreadHip = 2.f; S.SpreadAim = 0.6f; S.SpreadPerShot = 0.8f; S.MaxExtraSpread = 4.f; S.SpreadRecovery = 6.f;
			S.RecoilPitchMin = 1.2f; S.RecoilPitchMax = 1.8f; S.RecoilYaw = 0.6f;
			S.NoiseRange = 2500.f; S.ImpactImpulse = 3000.f;
			break;
		}
		return S;
	}
};

inline const TCHAR* ZSCWeaponTypeName(EZSCWeaponType Type)
{
	switch (Type)
	{
	case EZSCWeaponType::Shotgun: return TEXT("Escopeta");
	case EZSCWeaponType::Rifle:   return TEXT("Rifle");
	default:                      return TEXT("Pistola");
	}
}
