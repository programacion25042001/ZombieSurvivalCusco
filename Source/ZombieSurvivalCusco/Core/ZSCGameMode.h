// Zombie Survival Cusco - GameMode base de la partida.
// Define qué clases usa cada jugador (controlador, personaje, HUD) y crea los
// jugadores locales al empezar. Cada jugador local recibe su propio
// AZSCCharacter y AZSCPlayerController.
//
// Número de jugadores y modo de control (en este orden de prioridad):
//   1. Opciones del mapa:  ?Jugadores=2?Control=mandos   (Control = teclado | mandos)
//   2. Config/DefaultGame.ini, sección [/Script/ZombieSurvivalCusco.ZSCGameMode]

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ZSCLocalPlayersSubsystem.h"
#include "ZSCGameMode.generated.h"

UCLASS(Config = Game)
class ZOMBIESURVIVALCUSCO_API AZSCGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AZSCGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

protected:
	virtual void BeginPlay() override;

	/** Jugadores locales al empezar la partida (1 a 4). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "ZSC|Multijugador local", meta = (ClampMin = "1", ClampMax = "4"))
	int32 NumLocalPlayers = 2;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "ZSC|Multijugador local")
	EZSCInputMode InputMode = EZSCInputMode::KeyboardAndGamepads;
};
