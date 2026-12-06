// Zombie Survival Cusco - modo de juego del menú principal.

#include "ZSCMenuGameMode.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCMenuPlayerController.h"
#include "ZSCMenuHUD.h"
#include "ZSCLocalPlayersSubsystem.h"
#include "ZSCGameInstance.h"
#include "Engine/GameInstance.h"

AZSCMenuGameMode::AZSCMenuGameMode()
{
	PlayerControllerClass = AZSCMenuPlayerController::StaticClass();
	HUDClass = AZSCMenuHUD::StaticClass();
	DefaultPawnClass = nullptr;
}

void AZSCMenuGameMode::BeginPlay()
{
	Super::BeginPlay();
	// Al volver de una partida cooperativa, el menú se maneja con un solo jugador.
	if (UZSCLocalPlayersSubsystem* LocalPlayers = GetGameInstance()->GetSubsystem<UZSCLocalPlayersSubsystem>())
	{
		LocalPlayers->SetNumLocalPlayers(1);
	}
	// Quita el ajuste de pantalla dividida de la partida anterior.
	if (UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this))
	{
		GameInstance->ApplySettings(false);
	}
	UE_LOG(LogZSC, Log, TEXT("Menú principal."));
}
