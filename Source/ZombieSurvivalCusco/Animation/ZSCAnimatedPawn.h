// Zombie Survival Cusco - datos que UZSCAnimInstance lee de cualquier personaje animado
// (jugadores y zombis), sin depender de una clase concreta.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ZSCAnimatedPawn.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UZSCAnimatedPawn : public UInterface
{
	GENERATED_BODY()
};

class ZOMBIESURVIVALCUSCO_API IZSCAnimatedPawn
{
	GENERATED_BODY()

public:
	/** Torso en pose de apuntar (jugadores con el arma levantada). */
	virtual bool IsWeaponRaisedForAnim() const { return false; }

	/** Muerto: el grafo pasa a la animación de muerte y se queda en el último fotograma. */
	virtual bool IsDeadForAnim() const { return false; }

	/** true si el golpe mortal vino de frente (elige la animación de muerte). */
	virtual bool DiedFromFrontForAnim() const { return true; }
};
