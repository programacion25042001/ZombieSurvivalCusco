// Zombie Survival Cusco - GameInstance: vive durante toda la ejecución del juego.
// Punto central para datos que sobreviven entre mapas: opciones guardadas (sonido,
// gráficos, controles), personajes elegidos y paso entre el menú principal y la partida.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ZSCGameInstance.generated.h"

class UZSCSettingsSave;

UCLASS()
class ZOMBIESURVIVALCUSCO_API UZSCGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	static UZSCGameInstance* Get(const UObject* WorldContext);

	/** Mapa del menú principal y de la partida. */
	static constexpr const TCHAR* MenuMap = TEXT("/Game/ZombieSurvivalCusco/Maps/L_MenuPrincipal");
	static constexpr const TCHAR* GameMap = TEXT("/Game/ZombieSurvivalCusco/Maps/L_Cusco_Centro");

	UZSCSettingsSave* GetSettings() const { return Settings; }

	/** Guarda las opciones en disco. */
	void SaveSettings();

	/** Aplica gráficos y volumen general. bResolution: también ventana/pantalla completa. */
	void ApplySettings(bool bResolution);

	/**
	 * Pantalla dividida (2-4 jugadores): cada vista es media pantalla o menos, así que baja la
	 * resolución interna (como mucho 80 % / 70 % a 720p, menos en pantallas mayores, nunca por encima de la del nivel de calidad) y un nivel el posprocesado y los reflejos. Solo afecta a
	 * esta partida (no se guarda); ApplySettings() vuelve a los valores normales.
	 */
	void ApplySplitScreenTuning(int32 NumPlayers);

	/**
	 * Resolución interna (%) para pantalla dividida según jugadores y tamaño de la ventana.
	 * Nunca supera Ceiling (la del nivel de calidad elegido: Media usa 71 %).
	 */
	static float ComputeSplitScreenPercent(int32 NumPlayers, const FVector2D& ViewportSize, float Ceiling = 100.f);

	/** Personaje elegido por el jugador (1 a 4). */
	int32 GetCharacterChoice(int32 PlayerIndex) const;

	/** Empieza la partida con NumPlayers jugadores locales. */
	void StartGame(int32 NumPlayers);

	/** Vuelve al menú principal (deja un solo jugador local). */
	void ReturnToMainMenu();

private:
	/** Si cambia el tamaño de la ventana durante la partida, recalcula la resolución interna. */
	void HandleViewportResized(FViewport* Viewport, uint32 Unused);

	UPROPERTY(Transient)
	TObjectPtr<UZSCSettingsSave> Settings;

	/** Jugadores de la pantalla dividida con el ajuste activo (0 = sin ajuste). */
	int32 SplitScreenPlayers = 0;
	/** Resolución interna del nivel de calidad antes del ajuste (tope). */
	float SplitScreenCeiling = 100.f;
	/** Reintento mientras la ventana aún no tiene tamaño (al cargar el mapa). */
	FTimerHandle SplitScreenRetryTimer;
	FDelegateHandle ViewportResizedHandle;
};
