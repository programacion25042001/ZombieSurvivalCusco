// Zombie Survival Cusco - interfaz para objetos con los que el jugador puede interactuar (E / botón Y).
// Puertas, objetos recogibles, vehículos, etc. la implementarán en sus fases (7-9),
// en C++ o en Blueprint.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ZSCInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UZSCInteractable : public UInterface
{
	GENERATED_BODY()
};

class ZOMBIESURVIVALCUSCO_API IZSCInteractable
{
	GENERATED_BODY()

public:
	/** Se llama cuando un jugador pulsa Interactuar mirando a este actor. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ZSC|Interaccion")
	void Interact(APawn* InstigatorPawn);

	/** Texto para el HUD (Fase 10), por ejemplo "Abrir puerta". */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ZSC|Interaccion")
	FText GetInteractionText() const;
};
