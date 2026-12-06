// Zombie Survival Cusco - gestión del multijugador local.

#include "ZSCLocalPlayersSubsystem.h"
#include "ZombieSurvivalCusco.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameMapsSettings.h"

int32 UZSCLocalPlayersSubsystem::SetNumLocalPlayers(int32 DesiredPlayers)
{
	UGameInstance* GameInstance = GetGameInstance();
	const int32 Target = FMath::Clamp(DesiredPlayers, 1, ZSC::MaxLocalPlayers);

	// Crear los que faltan. El ControllerId coincide con el número de jugador - 1,
	// y es el que el motor usa para enrutar cada mando a su jugador.
	while (GameInstance->GetNumLocalPlayers() < Target)
	{
		const int32 ControllerId = GameInstance->GetNumLocalPlayers();
		FString Error;
		ULocalPlayer* NewPlayer = GameInstance->CreateLocalPlayer(ControllerId, Error, /*bSpawnPlayerController*/ true);
		if (!NewPlayer)
		{
			UE_LOG(LogZSC, Error, TEXT("No se pudo crear el jugador local %d: %s"), ControllerId + 1, *Error);
			break;
		}
		UE_LOG(LogZSC, Log, TEXT("Jugador local %d creado (ControllerId=%d)."), ControllerId + 1, ControllerId);
	}

	// Eliminar los sobrantes, empezando por el último (nunca el Jugador 1).
	while (GameInstance->GetNumLocalPlayers() > Target)
	{
		ULocalPlayer* LastPlayer = GameInstance->GetLocalPlayerByIndex(GameInstance->GetNumLocalPlayers() - 1);
		UE_LOG(LogZSC, Log, TEXT("Jugador local %d eliminado."), GameInstance->GetNumLocalPlayers());
		GameInstance->RemoveLocalPlayer(LastPlayer);
	}

	return GameInstance->GetNumLocalPlayers();
}

int32 UZSCLocalPlayersSubsystem::GetNumLocalPlayers() const
{
	return GetGameInstance()->GetNumLocalPlayers();
}

int32 UZSCLocalPlayersSubsystem::GetMaxLocalPlayers()
{
	return ZSC::MaxLocalPlayers;
}

void UZSCLocalPlayersSubsystem::SetInputMode(EZSCInputMode NewMode)
{
	InputMode = NewMode;

	// Con "saltar el Jugador 1", el primer mando va al Jugador 2 y el teclado queda para el Jugador 1.
	// Sin él, el mando N va al Jugador N. Solo se aplica cuando hay más de un jugador local.
	GetMutableDefault<UGameMapsSettings>()->SetSkipAssigningGamepadToPlayer1(NewMode == EZSCInputMode::KeyboardAndGamepads);

	UE_LOG(LogZSC, Log, TEXT("Modo de control: %s"),
		NewMode == EZSCInputMode::KeyboardAndGamepads ? TEXT("Jugador 1 teclado/ratón, resto con mandos") : TEXT("todos con mandos"));
}
