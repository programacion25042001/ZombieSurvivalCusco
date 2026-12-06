// Zombie Survival Cusco - gestión del multijugador local (misma computadora).
// Crea y elimina jugadores locales (1 a ZSC::MaxLocalPlayers) y decide qué
// dispositivo controla a cada uno. Cada jugador local recibe su propio
// PlayerController, personaje, cámara y vista en pantalla dividida.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ZSCLocalPlayersSubsystem.generated.h"

/** Cómo se reparten los dispositivos de entrada entre los jugadores locales. */
UENUM(BlueprintType)
enum class EZSCInputMode : uint8
{
	/** Jugador 1: teclado y ratón. Jugador 2, 3, 4: mandos 1, 2, 3. */
	KeyboardAndGamepads UMETA(DisplayName = "Teclado + mandos"),

	/** Jugador 1: mando 1 (el teclado también controla al Jugador 1). Jugador 2, 3, 4: mandos 2, 3, 4. */
	GamepadsOnly UMETA(DisplayName = "Solo mandos")
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API UZSCLocalPlayersSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Ajusta el número de jugadores locales creando o eliminando jugadores al final de la lista.
	 * Debe llamarse con un mapa de juego cargado para que los nuevos jugadores aparezcan.
	 * @return Número de jugadores locales tras el cambio.
	 */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Multijugador local")
	int32 SetNumLocalPlayers(int32 DesiredPlayers);

	UFUNCTION(BlueprintPure, Category = "ZSC|Multijugador local")
	int32 GetNumLocalPlayers() const;

	UFUNCTION(BlueprintPure, Category = "ZSC|Multijugador local")
	static int32 GetMaxLocalPlayers();

	/** Cambia el reparto de dispositivos. Se aplica de inmediato a la entrada siguiente. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Multijugador local")
	void SetInputMode(EZSCInputMode NewMode);

	UFUNCTION(BlueprintPure, Category = "ZSC|Multijugador local")
	EZSCInputMode GetInputMode() const { return InputMode; }

private:
	EZSCInputMode InputMode = EZSCInputMode::KeyboardAndGamepads;
};
