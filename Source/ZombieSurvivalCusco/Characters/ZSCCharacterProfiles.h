// Zombie Survival Cusco - personajes que se pueden elegir (Fase 10).
// Supervivientes ficticios del Cusco. Cada uno usa el maniquí del motor (Manny o Quinn)
// con un color propio; en fases posteriores se pueden sustituir por modelos de Blender.

#pragma once

#include "CoreMinimal.h"

class USkeletalMesh;
class USkeletalMeshComponent;

struct FZSCCharacterProfile
{
	const TCHAR* Name;
	const TCHAR* Role;
	const TCHAR* Description;
	/** true: malla de Quinn; false: Manny. */
	bool bQuinn;
	FLinearColor Tint;
};

namespace ZSCProfiles
{
	ZOMBIESURVIVALCUSCO_API int32 Num();
	/** Perfil (el índice se ajusta al rango válido). */
	ZOMBIESURVIVALCUSCO_API const FZSCCharacterProfile& Get(int32 Index);
	ZOMBIESURVIVALCUSCO_API USkeletalMesh* LoadMesh(const FZSCCharacterProfile& Profile);
	/** Cambia la malla (si hace falta) y pinta todas las ranuras de material con el color del perfil. */
	ZOMBIESURVIVALCUSCO_API void ApplyToMesh(USkeletalMeshComponent* Mesh, int32 Index);
	/** Color de identificación de cada jugador en la interfaz (1 a 4). */
	ZOMBIESURVIVALCUSCO_API FLinearColor PlayerColor(int32 PlayerIndex);
}
