// Zombie Survival Cusco - modo de juego del menú principal (Fase 10).
// Un solo jugador local, sin personaje: la cámara del menú muestra la escena 3D y el
// HUD del menú dibuja las opciones.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ZSCMenuGameMode.generated.h"

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AZSCMenuGameMode();

	/** En el menú nadie tiene personaje. */
	virtual void RestartPlayer(AController* NewPlayer) override {}

protected:
	virtual void BeginPlay() override;
};
