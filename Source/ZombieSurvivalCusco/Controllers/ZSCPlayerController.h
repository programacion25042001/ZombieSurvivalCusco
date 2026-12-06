// Zombie Survival Cusco - controlador de jugador.
// Hay una instancia por jugador local. Cada una registra sus propios
// contextos de entrada (Enhanced Input) en su LocalPlayer, por lo que la
// entrada de un jugador nunca mueve el personaje de otro.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ZSCPlayerController.generated.h"

class UInputMappingContext;

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AZSCPlayerController();

	// --- Menú de pausa (Esc / Start) ---
	bool IsPauseMenuOpen() const { return bPauseMenuOpen; }
	bool IsShowingPauseControls() const { return bPauseShowControls; }
	int32 GetPauseSelection() const { return PauseSelection; }
	static const TArray<FString>& GetPauseItems();
	/** El HUD informa de dónde dibujó cada fila del menú de pausa (para el ratón). */
	void SetPauseItemRects(const TArray<FBox2D>& Rects) { PauseItemRects = Rects; }

	/** Prueba: cambia la hora del día (0-24). Ej.: ZSCHora 21 */
	UFUNCTION(Exec)
	void ZSCHora(float Hora);
	/** Prueba: activa (1) o quita (0) la lluvia. Ej.: ZSCLluvia 1 */
	UFUNCTION(Exec)
	void ZSCLluvia(int32 Activar);
	/** Prueba: resumen de rendimiento cada 10 s en el registro (1) o apagado (0). Ej.: ZSCRendimiento 1 */
	UFUNCTION(Exec)
	void ZSCRendimiento(int32 Activar = 1);

	// --- Comandos de consola para probar animaciones (tecla º / ` abre la consola) ---

	/** Aplica daño al jugador N (1-4). Espalda=1 simula un golpe por detrás. Retraso en segundos. Ej.: ZSCDanio 30 1 0 2 */
	UFUNCTION(Exec)
	void ZSCDanio(float Cantidad = 25.f, int32 Jugador = 1, int32 Espalda = 0, float Retraso = 0.f);

	/** Reaparece al jugador N (1-4) con salud completa. Ej.: ZSCReaparecer 1 */
	UFUNCTION(Exec)
	void ZSCReaparecer(int32 Jugador = 1);

	/** Daño a los zombis a menos de Radio cm del jugador 1 (prueba). Ej.: ZSCDanioZombis 50 600 */
	UFUNCTION(Exec)
	void ZSCDanioZombis(float Cantidad = 50.f, float Radio = 600.f);

	/** Genera un zombi a Distancia cm delante del jugador 1. Tipo: 0 caminante, 1 corredor, 2 tanque, 3 gritón. Ej.: ZSCZombi 2 1500 */
	UFUNCTION(Exec)
	void ZSCZombi(int32 Tipo = 0, float Distancia = 1500.f);

	/** Da un arma al jugador N con su munición inicial. Tipo: 0 pistola, 1 escopeta, 2 rifle. Ej.: ZSCArma 2 1 */
	UFUNCTION(Exec)
	void ZSCArma(int32 Tipo = 2, int32 Jugador = 1);

	/** Añade munición de reserva a todas las armas del jugador N. Ej.: ZSCMunicion 100 2 */
	UFUNCTION(Exec)
	void ZSCMunicion(int32 Cantidad = 100, int32 Jugador = 1);

	/** Prueba: el jugador N apunta (1) o deja de apuntar (0). Ej.: ZSCApuntar 1 1 */
	UFUNCTION(Exec)
	void ZSCApuntar(int32 Activar = 1, int32 Jugador = 1);

	/** Prueba: colocación del arma en la mano del jugador N (hueso, posición cm, giro grados). */
	UFUNCTION(Exec)
	void ZSCAjustarArma(FName Hueso, float X, float Y, float Z, float Pitch, float Yaw, float Roll, int32 Jugador = 1);

	/** Prueba: orienta la cámara del jugador N (grados). Ej.: ZSCCamara 90 -10 1 */
	UFUNCTION(Exec)
	void ZSCCamara(float Yaw, float Pitch = 0.f, int32 Jugador = 1);

	/** Prueba: el jugador N no recibe daño (1) o sí (0). Ej.: ZSCDios 1 2 */
	UFUNCTION(Exec)
	void ZSCDios(int32 Activar = 1, int32 Jugador = 1);

	/**
	 * Prueba (Fase 8): lleva al jugador N a un lugar del mapa del Cusco.
	 * 0 plaza, 1 catedral, 2 Hatun Rumiyoq, 3 calle Suecia, 4 mirador, 5 Sacsayhuamán, 6 mercado, 7 almacén, 8 botica, 9 Loreto.
	 * Ej.: ZSCIr 4 1
	 */
	UFUNCTION(Exec)
	void ZSCIr(int32 Lugar = 0, int32 Jugador = 1);

	// --- Misiones (Fase 9) ---

	/** Empieza la misión N (1-7). Ej.: ZSCMision 4 */
	UFUNCTION(Exec)
	void ZSCMision(int32 Numero = 1);

	/** Da por cumplido el objetivo actual. */
	UFUNCTION(Exec)
	void ZSCCumplir();

	// --- Supervivencia (Fase 7) ---

	/** Da objetos al jugador N. Tipo: 0 botiquín, 1 venda, 2 comida, 3 agua, 4 chatarra, 5 tela, 6 combustible. Ej.: ZSCObjeto 0 2 1 */
	UFUNCTION(Exec)
	void ZSCObjeto(int32 Tipo = 0, int32 Cantidad = 1, int32 Jugador = 1);

	/** Fija salud, resistencia, hambre y sed del jugador N (-1 = no cambiar). Ej.: ZSCEstado 40 -1 10 5 1 */
	UFUNCTION(Exec)
	void ZSCEstado(float Salud = -1.f, float Resistencia = -1.f, float Hambre = -1.f, float Sed = -1.f, int32 Jugador = 1);

	/** Acelera el hambre y la sed de todos los jugadores (1 = normal). Ej.: ZSCNecesidades 60 */
	UFUNCTION(Exec)
	void ZSCNecesidades(float Escala = 1.f);

	/** El jugador N usa un objeto de ese tipo si lo tiene. Ej.: ZSCUsar 0 2 */
	UFUNCTION(Exec)
	void ZSCUsar(int32 Tipo = 0, int32 Jugador = 1);

	/** El jugador N da el objeto seleccionado al compañero más cercano. Ej.: ZSCDar 1 */
	UFUNCTION(Exec)
	void ZSCDar(int32 Jugador = 1);

protected:
	virtual void SetupInputComponent() override;

private:
	void TogglePauseMenu();
	void PauseUp();
	void PauseDown();
	void PauseAccept();
	void PauseBack();
	void PauseClick();
	void ClosePauseMenu();

	bool bPauseMenuOpen = false;
	bool bPauseShowControls = false;
	int32 PauseSelection = 0;
	TArray<FBox2D> PauseItemRects;

protected:

	/** Contextos de entrada que se activan para este jugador (teclado/ratón y mando). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Entrada")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;
};
