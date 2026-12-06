// Zombie Survival Cusco - estilo común de la interfaz (Fase 10).
// Funciones de dibujo compartidas por el menú principal, el menú de pausa y el HUD:
// texto con sombra, paneles, listas de opciones y la tabla de controles.

#pragma once

#include "CoreMinimal.h"

class AHUD;
class UFont;

/** Una fila de un menú. Las ajustables muestran "‹ valor ›" y cambian con izquierda/derecha. */
struct FZSCMenuItem
{
	FString Label;
	FString Value;
	bool bAdjustable = false;
};

namespace ZSCUI
{
	inline const FLinearColor Gold(1.f, 0.78f, 0.32f);
	inline const FLinearColor Blood(0.78f, 0.06f, 0.05f);
	inline const FLinearColor TextDim(0.72f, 0.72f, 0.72f);

	ZOMBIESURVIVALCUSCO_API UFont* Font();
	ZOMBIESURVIVALCUSCO_API FVector2D Measure(AHUD* HUD, const FString& Text, float Scale);
	ZOMBIESURVIVALCUSCO_API void Text(AHUD* HUD, const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bShadow = true);
	ZOMBIESURVIVALCUSCO_API void Panel(AHUD* HUD, float X, float Y, float W, float H, float Alpha = 0.6f);
	ZOMBIESURVIVALCUSCO_API void Frame(AHUD* HUD, float X, float Y, float W, float H, const FLinearColor& Color, float Thickness);

	/**
	 * Lista de opciones. Devuelve la altura usada. Si OutRects no es nulo, guarda el
	 * rectángulo de cada fila (para el ratón).
	 */
	ZOMBIESURVIVALCUSCO_API float MenuList(AHUD* HUD, const TArray<FZSCMenuItem>& Items, int32 Selected, float X, float Y, float W,
		float Scale, TArray<FBox2D>* OutRects = nullptr);

	/** Tabla de controles (teclado/ratón y mando). Devuelve la altura usada. */
	ZOMBIESURVIVALCUSCO_API float ControlsTable(AHUD* HUD, float X, float Y, float W, float Scale);
}
