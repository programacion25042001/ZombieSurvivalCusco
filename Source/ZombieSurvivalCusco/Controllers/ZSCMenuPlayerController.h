// Zombie Survival Cusco - controlador del menú principal (Fase 10).
// Lleva el estado del menú (pantalla y opción seleccionada), responde al teclado, al ratón
// y al mando, aplica y guarda las opciones, mueve la cámara de la escena y actualiza las
// vistas previas 3D de los personajes. AZSCMenuHUD dibuja lo que este controlador indica.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ZSCUIStyle.h"
#include "ZSCMenuPlayerController.generated.h"

enum class EZSCSound : uint8;

class ACameraActor;
class AZSCMenuFigure;
class UAudioComponent;
class UZSCSettingsSave;

UENUM()
enum class EZSCMenuScreen : uint8
{
	Main,
	Multiplayer,
	Characters,
	Settings,
	Controls,
	ConfirmExit
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AZSCMenuPlayerController();

	virtual void Tick(float DeltaSeconds) override;

	EZSCMenuScreen GetScreen() const { return Screen; }
	FString GetScreenTitle() const;
	void BuildItems(TArray<FZSCMenuItem>& OutItems) const;
	int32 GetSelected() const { return Selected; }
	/** Jugadores cuyo personaje se muestra en la escena. */
	int32 GetShownPreviews() const;
	const TArray<TObjectPtr<AZSCMenuFigure>>& GetFigures() const { return Figures; }
	/** El HUD informa de dónde dibujó cada fila (para el ratón). */
	void SetItemRects(const TArray<FBox2D>& Rects) { ItemRects = Rects; }

	// --- Pruebas (consola) ---
	UFUNCTION(Exec)
	void ZSCMenu(int32 Pantalla);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void NavUp() { Navigate(-1); }
	void NavDown() { Navigate(1); }
	void NavLeft() { Adjust(-1); }
	void NavRight() { Adjust(1); }
	void Navigate(int32 Direction);
	void Adjust(int32 Direction);
	void Accept();
	void Back();
	void Click();
	void OpenScreen(EZSCMenuScreen NewScreen, int32 NewSelected = 0);
	void RefreshPreviews();
	void PlayUISound(EZSCSound Sound) const;
	int32 GetItemCount() const;
	UZSCSettingsSave* Settings() const;

	EZSCMenuScreen Screen = EZSCMenuScreen::Main;
	int32 Selected = 0;
	/** Opción del menú principal desde la que se abrió la pantalla actual (para volver a ella). */
	int32 ReturnIndex = 0;
	TArray<FBox2D> ItemRects;
	FVector2D LastMouse = FVector2D(-1.f, -1.f);

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> MenuCamera;
	FRotator CameraBaseRotation;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AZSCMenuFigure>> Figures;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;
};
