// Zombie Survival Cusco - gestor de cámara por jugador.
// Cada controlador de jugador tiene su propio PlayerCameraManager, por lo que
// los límites de la cámara se aplican por separado en pantalla dividida.

#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "ZSCPlayerCameraManager.generated.h"

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	AZSCPlayerCameraManager();
};
