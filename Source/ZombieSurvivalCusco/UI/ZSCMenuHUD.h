// Zombie Survival Cusco - interfaz del menú principal (Fase 10).
// Dibuja sobre la escena 3D del menú: título, panel lateral con las opciones de la
// pantalla actual, nombres de los personajes elegidos, tabla de controles y ayudas.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ZSCMenuHUD.generated.h"

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCMenuHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
