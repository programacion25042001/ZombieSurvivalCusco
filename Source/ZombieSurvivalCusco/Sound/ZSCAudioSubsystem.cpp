// Zombie Survival Cusco - sonido del juego.

#include "ZSCAudioSubsystem.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCGameInstance.h"
#include "ZSCSettingsSave.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	struct FZSCSoundFiles
	{
		const TCHAR* Folder;
		TArray<const TCHAR*> Names;
	};

	/** Archivos de cada sonido, en el mismo orden que EZSCSound. */
	const TArray<FZSCSoundFiles>& SoundFiles()
	{
		static const TArray<FZSCSoundFiles> Files = {
			{ TEXT("Zombis"), { TEXT("S_Zombi_Gemido_1"), TEXT("S_Zombi_Gemido_2"), TEXT("S_Zombi_Gemido_3") } },
			{ TEXT("Zombis"), { TEXT("S_Zombi_Ataque") } },
			{ TEXT("Zombis"), { TEXT("S_Zombi_Grito") } },
			{ TEXT("Zombis"), { TEXT("S_Zombi_Muerte") } },
			{ TEXT("Jugador"), { TEXT("S_Paso_1"), TEXT("S_Paso_2"), TEXT("S_Paso_3"), TEXT("S_Paso_4") } },
			{ TEXT("Jugador"), { TEXT("S_Jugador_Golpe") } },
			{ TEXT("Jugador"), { TEXT("S_Recoger") } },
			{ TEXT("Interfaz"), { TEXT("S_UI_Mover") } },
			{ TEXT("Interfaz"), { TEXT("S_UI_Aceptar") } },
			{ TEXT("Interfaz"), { TEXT("S_UI_Atras") } },
			{ TEXT("Musica"), { TEXT("S_Mision_Nueva") } },
			{ TEXT("Musica"), { TEXT("S_Mision_Completada") } },
			{ TEXT("Musica"), { TEXT("S_Mision_Fallida") } },
			{ TEXT("Ambiente"), { TEXT("S_Trueno") } },
			{ TEXT("Ambiente"), { TEXT("S_Ambiente_Viento") } },
			{ TEXT("Ambiente"), { TEXT("S_Lluvia_Bucle") } },
			{ TEXT("Musica"), { TEXT("S_Musica_Menu") } },
			{ TEXT("Musica"), { TEXT("S_Musica_Exploracion") } },
			{ TEXT("Musica"), { TEXT("S_Musica_Tension") } },
		};
		return Files;
	}
}

void UZSCAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const TArray<FZSCSoundFiles>& Files = SoundFiles();
	check(Files.Num() == static_cast<int32>(EZSCSound::Count));
	int32 Missing = 0;
	for (const FZSCSoundFiles& Entry : Files)
	{
		const int32 First = Sounds.Num();
		for (const TCHAR* Name : Entry.Names)
		{
			const FString Path = FString::Printf(TEXT("/Game/ZombieSurvivalCusco/Audio/%s/%s.%s"), Entry.Folder, Name, Name);
			if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path))
			{
				Sounds.Add(Sound);
			}
			else
			{
				++Missing;
				UE_LOG(LogZSC, Warning, TEXT("Sonido no encontrado: %s"), *Path);
			}
		}
		Ranges.Add(FIntPoint(First, Sounds.Num() - First));
	}

	// Atenuación de los sonidos del mundo (zombis, pasos, golpes): se oyen hasta unos 30 m.
	WorldAttenuation = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& Att = WorldAttenuation->Attenuation;
	Att.bAttenuate = true;
	Att.bSpatialize = true;
	Att.AttenuationShape = EAttenuationShape::Sphere;
	Att.AttenuationShapeExtents = FVector(250.f, 0.f, 0.f);
	Att.FalloffDistance = 2800.f;
	Att.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;

	UE_LOG(LogZSC, Log, TEXT("Audio: %d sonidos cargados (%d no encontrados)."), Sounds.Num(), Missing);
}

UZSCAudioSubsystem* UZSCAudioSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UZSCAudioSubsystem>() : nullptr;
}

USoundBase* UZSCAudioSubsystem::GetSound(EZSCSound Sound) const
{
	const int32 Index = static_cast<int32>(Sound);
	if (!Ranges.IsValidIndex(Index) || Ranges[Index].Y <= 0)
	{
		return nullptr;
	}
	const FIntPoint Range = Ranges[Index];
	return Sounds[Range.X + FMath::RandRange(0, Range.Y - 1)];
}

EZSCSoundCategory UZSCAudioSubsystem::GetCategory(EZSCSound Sound)
{
	switch (Sound)
	{
	case EZSCSound::UIMove:
	case EZSCSound::UIAccept:
	case EZSCSound::UIBack:
		return EZSCSoundCategory::Interface;
	case EZSCSound::MissionNew:
	case EZSCSound::MissionComplete:
	case EZSCSound::MissionFailed:
	case EZSCSound::MusicMenu:
	case EZSCSound::MusicExplore:
	case EZSCSound::MusicTension:
		return EZSCSoundCategory::Music;
	case EZSCSound::Thunder:
	case EZSCSound::Wind:
	case EZSCSound::Rain:
		return EZSCSoundCategory::Ambience;
	default:
		return EZSCSoundCategory::Effects;
	}
}

float UZSCAudioSubsystem::GetCategoryVolume(EZSCSoundCategory Category) const
{
	const UZSCGameInstance* GameInstance = Cast<UZSCGameInstance>(GetGameInstance());
	const UZSCSettingsSave* Settings = GameInstance ? GameInstance->GetSettings() : nullptr;
	if (!Settings)
	{
		return 1.f;
	}
	switch (Category)
	{
	case EZSCSoundCategory::Music:     return Settings->MusicVolume;
	case EZSCSoundCategory::Interface: return Settings->EffectsVolume;
	default:                           return Settings->EffectsVolume;
	}
}

void UZSCAudioSubsystem::Play2D(const UObject* WorldContext, EZSCSound Sound, float Volume, float Pitch) const
{
	const float Final = Volume * GetCategoryVolume(GetCategory(Sound));
	if (USoundBase* Asset = GetSound(Sound); Asset && Final > 0.001f)
	{
		UGameplayStatics::PlaySound2D(WorldContext, Asset, Final, Pitch);
	}
}

void UZSCAudioSubsystem::PlayAt(const UObject* WorldContext, EZSCSound Sound, const FVector& Location, float Volume, float Pitch) const
{
	const float Final = Volume * GetCategoryVolume(GetCategory(Sound));
	if (USoundBase* Asset = GetSound(Sound); Asset && Final > 0.001f)
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Asset, Location, Final, Pitch, 0.f, WorldAttenuation);
	}
}

UAudioComponent* UZSCAudioSubsystem::CreateLoop(UObject* Owner, EZSCSound Sound) const
{
	USoundBase* Asset = GetSound(Sound);
	if (!Asset || !Owner)
	{
		return nullptr;
	}
	UAudioComponent* Component = UGameplayStatics::CreateSound2D(Owner, Asset, 1.f, 1.f, 0.f, nullptr, /*bPersistAcrossLevelTransition*/ false, /*bAutoDestroy*/ false);
	if (Component)
	{
		Component->bIsUISound = false;
		Component->SetVolumeMultiplier(0.001f);
		Component->Play();
	}
	return Component;
}

void UZSCAudioSubsystem::ApplyMasterVolume(const UObject* WorldContext) const
{
	const UZSCGameInstance* GameInstance = Cast<UZSCGameInstance>(GetGameInstance());
	const UZSCSettingsSave* Settings = GameInstance ? GameInstance->GetSettings() : nullptr;
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (Settings && World)
	{
		if (FAudioDeviceHandle Device = World->GetAudioDevice())
		{
			Device->SetTransientPrimaryVolume(Settings->MasterVolume);
		}
	}
}
