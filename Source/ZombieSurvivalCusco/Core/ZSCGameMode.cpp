// Zombie Survival Cusco - GameMode base de la partida.

#include "ZSCGameMode.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCPlayerController.h"
#include "ZSCCharacter.h"
#include "ZSCHUD.h"
#include "ZSCEnvironment.h"
#include "ZSCGameInstance.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"

AZSCGameMode::AZSCGameMode()
{
	PlayerControllerClass = AZSCPlayerController::StaticClass();
	DefaultPawnClass = AZSCCharacter::StaticClass();
	HUDClass = AZSCHUD::StaticClass();
}

void AZSCGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (UGameplayStatics::HasOption(Options, TEXT("Jugadores")))
	{
		NumLocalPlayers = UGameplayStatics::GetIntOption(Options, TEXT("Jugadores"), NumLocalPlayers);
	}

	const FString Control = UGameplayStatics::ParseOption(Options, TEXT("Control"));
	if (Control.Equals(TEXT("mandos"), ESearchCase::IgnoreCase))
	{
		InputMode = EZSCInputMode::GamepadsOnly;
	}
	else if (Control.Equals(TEXT("teclado"), ESearchCase::IgnoreCase))
	{
		InputMode = EZSCInputMode::KeyboardAndGamepads;
	}

	NumLocalPlayers = FMath::Clamp(NumLocalPlayers, 1, ZSC::MaxLocalPlayers);
}

void AZSCGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Ambientación (día/noche, clima, música) si el mapa no trae una.
	if (!AZSCEnvironment::Get(this))
	{
		GetWorld()->SpawnActor<AZSCEnvironment>();
	}

	// El multijugador es local (una sola computadora): no se crean jugadores extra en red.
	if (GetNetMode() != NM_Standalone)
	{
		return;
	}

	if (UZSCLocalPlayersSubsystem* LocalPlayers = GetGameInstance()->GetSubsystem<UZSCLocalPlayersSubsystem>())
	{
		LocalPlayers->SetInputMode(InputMode);
		const int32 Created = LocalPlayers->SetNumLocalPlayers(NumLocalPlayers);
		UE_LOG(LogZSC, Log, TEXT("Partida con %d jugador(es) local(es)."), Created);
		// Calidad normal de las opciones y, con pantalla dividida, el ajuste para ganar fluidez.
		if (UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this))
		{
			GameInstance->ApplySettings(false);
			GameInstance->ApplySplitScreenTuning(Created);
		}
	}
}

void AZSCGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (const ULocalPlayer* LocalPlayer = NewPlayer ? NewPlayer->GetLocalPlayer() : nullptr)
	{
		UE_LOG(LogZSC, Log, TEXT("Jugador local conectado: ControllerId=%d, Controlador=%s"),
			LocalPlayer->GetControllerId(), *GetNameSafe(NewPlayer));
	}
}

AActor* AZSCGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Cada jugador aparece en el PlayerStart con la etiqueta "JugadorN" (N = 1..4).
	const APlayerController* PC = Cast<APlayerController>(Player);
	const ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;
	if (LocalPlayer)
	{
		const FName WantedTag(*FString::Printf(TEXT("Jugador%d"), LocalPlayer->GetControllerId() + 1));
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (It->PlayerStartTag == WantedTag)
			{
				return *It;
			}
		}
	}

	// Mapa sin etiquetas: comportamiento por defecto del motor (busca un PlayerStart libre).
	return Super::ChoosePlayerStart_Implementation(Player);
}
