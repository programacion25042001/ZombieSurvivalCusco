// Zombie Survival Cusco - tipos de zombi y sus valores por defecto.

#pragma once

#include "CoreMinimal.h"
#include "ZSCZombieTypes.generated.h"

UENUM(BlueprintType)
enum class EZSCZombieType : uint8
{
	/** Lento pero persistente: tarda en olvidar al jugador. */
	Walker   UMETA(DisplayName = "Caminante"),
	/** Rápido y peligroso, poca salud. */
	Runner   UMETA(DisplayName = "Corredor"),
	/** Resistente y fuerte, más grande y lento. */
	Tank     UMETA(DisplayName = "Tanque"),
	/** Especial "Gritón": al ver a un jugador grita y atrae a los zombis cercanos. */
	Screamer UMETA(DisplayName = "Especial (Gritón)")
};

/** Valores de juego de un tipo de zombi. Distancias en cm, tiempos en segundos. */
USTRUCT(BlueprintType)
struct FZSCZombieStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float MaxHealth = 100.f;
	/** Velocidad al patrullar o investigar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float PatrolSpeed = 90.f;
	/** Velocidad al perseguir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float ChaseSpeed = 160.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float AttackDamage = 15.f;
	/** Distancia de ataque entre los bordes de las cápsulas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float AttackRange = 80.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float AttackCooldown = 1.6f;
	/** Velocidad de la animación de ataque (más alta = golpe más rápido). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float AttackPlayRate = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float SightRadius = 1500.f;
	/** Tiempo sin ver al objetivo antes de ir a su última posición conocida. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float LoseSightTime = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") float RotationRate = 360.f;
	/** Color del prototipo (parámetro "Paint Tint" del material del maniquí). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zombi") FLinearColor Tint = FLinearColor(0.25f, 0.32f, 0.2f);

	/** Valores por defecto de cada tipo. */
	static FZSCZombieStats ForType(EZSCZombieType Type)
	{
		FZSCZombieStats S;
		switch (Type)
		{
		case EZSCZombieType::Walker:
			S.MaxHealth = 100.f; S.PatrolSpeed = 90.f; S.ChaseSpeed = 160.f;
			S.AttackDamage = 15.f; S.AttackRange = 80.f; S.AttackCooldown = 1.6f; S.AttackPlayRate = 1.f;
			S.SightRadius = 1500.f; S.LoseSightTime = 10.f; S.Scale = 1.f; S.RotationRate = 300.f;
			S.Tint = FLinearColor(0.25f, 0.32f, 0.2f);
			break;
		case EZSCZombieType::Runner:
			S.MaxHealth = 70.f; S.PatrolSpeed = 150.f; S.ChaseSpeed = 520.f;
			S.AttackDamage = 10.f; S.AttackRange = 70.f; S.AttackCooldown = 1.0f; S.AttackPlayRate = 1.4f;
			S.SightRadius = 1800.f; S.LoseSightTime = 4.f; S.Scale = 0.95f; S.RotationRate = 540.f;
			S.Tint = FLinearColor(0.45f, 0.12f, 0.1f);
			break;
		case EZSCZombieType::Tank:
			S.MaxHealth = 400.f; S.PatrolSpeed = 80.f; S.ChaseSpeed = 210.f;
			S.AttackDamage = 35.f; S.AttackRange = 100.f; S.AttackCooldown = 2.4f; S.AttackPlayRate = 0.8f;
			S.SightRadius = 1300.f; S.LoseSightTime = 6.f; S.Scale = 1.3f; S.RotationRate = 180.f;
			S.Tint = FLinearColor(0.12f, 0.14f, 0.11f);
			break;
		case EZSCZombieType::Screamer:
			S.MaxHealth = 80.f; S.PatrolSpeed = 100.f; S.ChaseSpeed = 300.f;
			S.AttackDamage = 10.f; S.AttackRange = 80.f; S.AttackCooldown = 1.5f; S.AttackPlayRate = 1.f;
			S.SightRadius = 2000.f; S.LoseSightTime = 5.f; S.Scale = 1.f; S.RotationRate = 360.f;
			S.Tint = FLinearColor(0.35f, 0.15f, 0.45f);
			break;
		}
		return S;
	}
};

inline const TCHAR* ZSCZombieTypeName(EZSCZombieType Type)
{
	switch (Type)
	{
	case EZSCZombieType::Walker:   return TEXT("Caminante");
	case EZSCZombieType::Runner:   return TEXT("Corredor");
	case EZSCZombieType::Tank:     return TEXT("Tanque");
	case EZSCZombieType::Screamer: return TEXT("Griton");
	}
	return TEXT("?");
}
