// Zombie Survival Cusco - HUD provisional de cada jugador (Fase 6).
// En pantalla dividida cada jugador tiene su propio HUD, dibujado en su parte de la pantalla:
// mira (se abre con la dispersión del arma), arma equipada, munición, salud, resistencia,
// hambre, sed, inventario y avisos.
// Fase 10: estado del equipo, marcas sobre los compañeros, aviso de daño y menú de pausa.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ZSCHUD.generated.h"

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(const TCHAR* Label, float X, float Y, float Width, float Height, float Pct, const FLinearColor& Color, float UIScale);
	void DrawCrosshair(float CenterX, float CenterY, float GapPixels, const FLinearColor& Color);
	void DrawTextShadowed(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale);
	/** Misión (Fase 9): objetivo arriba a la izquierda, indicador en pantalla y avisos grandes. */
	void DrawMission(const class AZSCCharacter* Character, float UIScale);
	void DrawBanner(float UIScale);
	/** Todo lo de la partida para este jugador (lo de antes de la Fase 10). */
	void DrawGameplay();
	/** Arriba a la derecha: nombre, salud y estado de cada jugador. */
	void DrawTeamStatus(const class AZSCCharacter* Self, float UIScale);
	/** Nombre y salud sobre los compañeros visibles. */
	void DrawTeammateMarkers(const class AZSCCharacter* Self, float UIScale);
	/** Bordes rojos al recibir daño y con poca salud. */
	void DrawDamageFlash(const class AZSCCharacter* Self);
	void DrawPauseMenu(float UIScale);

	float LastHealth = -1.f;
	float DamageFlashTime = -100.f;
};
