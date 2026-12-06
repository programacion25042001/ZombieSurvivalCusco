// Zombie Survival Cusco - ambientación de la partida.

#include "ZSCEnvironment.h"
#include "ZombieSurvivalCusco.h"
#include "ZSCAudioSubsystem.h"
#include "ZSCGameInstance.h"
#include "ZSCSettingsSave.h"
#include "ZSCZombie.h"
#include "ZSCCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

TWeakObjectPtr<AZSCEnvironment> AZSCEnvironment::Instance;

namespace
{
	/** Caja de lluvia alrededor de la cámara (cm). El material desplaza cada gota hacia abajo RainHeight. */
	constexpr float RainHalfSize = 800.f;
	constexpr float RainHeight = 1800.f;

	float SmoothStep(float Edge0, float Edge1, float X)
	{
		const float T = FMath::Clamp((X - Edge0) / (Edge1 - Edge0), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

AZSCEnvironment::AZSCEnvironment()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // después de mover las cámaras

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Luna"));
	Moon->SetupAttachment(RootComponent);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetRelativeRotation(FRotator(-48.f, 125.f, 0.f));
	Moon->SetIntensity(0.f);
	Moon->SetLightColor(FLinearColor(0.55f, 0.66f, 1.f));
	Moon->SetAtmosphereSunLight(false);
	Moon->SetCastShadows(false);
	// El sol manda en la niebla volumétrica y los translúcidos (evita el aviso de dos luces).
	Moon->SetForwardShadingPriority(-1);
	Moon->SetVisibility(false);
}

AZSCEnvironment* AZSCEnvironment::Get(const UObject* WorldContext)
{
	AZSCEnvironment* Env = Instance.Get();
	return Env && WorldContext && Env->GetWorld() == WorldContext->GetWorld() ? Env : nullptr;
}

void AZSCEnvironment::BeginPlay()
{
	Super::BeginPlay();
	Instance = this;

	if (const UZSCGameInstance* GameInstance = UZSCGameInstance::Get(this))
	{
		if (const UZSCSettingsSave* Settings = GameInstance->GetSettings())
		{
			bDayNight = Settings->bDayNightCycle;
			bWeather = Settings->bWeather;
		}
	}
	Hour = StartHour;
	WeatherTimer = FMath::FRandRange(WeatherPeriod.X * 0.5f, WeatherPeriod.Y * 0.5f);
	FindSceneActors();

	if (UMaterialInterface* RainBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Lluvia.M_ZSC_Lluvia")))
	{
		RainMaterial = UMaterialInstanceDynamic::Create(RainBase, this);
	}

	if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
	{
		Audio->ApplyMasterVolume(this);
		WindLoop = Audio->CreateLoop(this, EZSCSound::Wind);
		RainLoop = Audio->CreateLoop(this, EZSCSound::Rain);
		MusicExplore = Audio->CreateLoop(this, EZSCSound::MusicExplore);
		MusicTension = Audio->CreateLoop(this, EZSCSound::MusicTension);
	}

	UpdateSky();
	UE_LOG(LogZSC, Log, TEXT("Ambiente: hora %.1f, ciclo día/noche %s, clima %s, sol %s, niebla %s."), Hour,
		bDayNight ? TEXT("sí") : TEXT("no"), bWeather ? TEXT("sí") : TEXT("no"),
		Sun.IsValid() ? TEXT("sí") : TEXT("no"), Fog.IsValid() ? TEXT("sí") : TEXT("no"));
}

void AZSCEnvironment::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Instance.Get() == this)
	{
		Instance.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void AZSCEnvironment::FindSceneActors()
{
	UWorld* World = GetWorld();
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		Sun = *It;
		if (UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
		{
			Light->SetMobility(EComponentMobility::Movable);
			SunIntensity = Light->Intensity;
		}
		break;
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		SkyLight = *It;
		USkyLightComponent* SkyComp = It->GetLightComponent();
		SkyIntensity = SkyComp->Intensity;
		// La captura en tiempo real recalcula el cielo cada fotograma y, con el sol en movimiento,
		// colgaba la GPU integrada (DXGI_ERROR_DEVICE_HUNG). Se usa la captura única de la carga
		// y de noche solo se baja la intensidad (abajo, en UpdateSky).
		if (SkyComp->bRealTimeCapture)
		{
			SkyComp->SetRealTimeCapture(false);
		}
		break;
	}
	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		Fog = *It;
		FogDensity = It->GetComponent()->FogDensity;
		FogColor = It->GetComponent()->FogInscatteringLuminance;
		break;
	}
	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		if (It->bUnbound)
		{
			PostProcess = *It;
			ExposureMin = It->Settings.AutoExposureMinBrightness;
			ExposureMax = It->Settings.AutoExposureMaxBrightness;
			It->Settings.bOverride_AutoExposureMinBrightness = true;
			It->Settings.bOverride_AutoExposureMaxBrightness = true;
			break;
		}
	}
}

void AZSCEnvironment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDayNight)
	{
		Hour = FMath::Fmod(Hour + DeltaSeconds * 24.f / (DayLengthMinutes * 60.f), 24.f);
	}
	UpdateWeather(DeltaSeconds);
	UpdateSky();
	UpdateRain();
	UpdateTension(DeltaSeconds);
	UpdateAudio();
}

void AZSCEnvironment::UpdateSky()
{
	// Elevación del sol: sale a las 6, máximo a mediodía (70°), se pone a las 18.
	SunElevation = 70.f * FMath::Sin(PI * (Hour - 6.f) / 12.f);
	NightFactor = 1.f - SmoothStep(-10.f, 6.f, SunElevation);
	const float Now = GetWorld()->GetTimeSeconds();
	const float Flash = FMath::Max(0.f, 1.f - (Now - FlashTime) / 0.25f);

	UDirectionalLightComponent* SunLight = Sun.IsValid() ? Cast<UDirectionalLightComponent>(Sun->GetLightComponent()) : nullptr;
	if (UDirectionalLightComponent* Light = SunLight)
	{
		// Recorre el cielo de este a oeste (el cielo de SkyAtmosphere sigue a esta luz).
		const float Yaw = -100.f + (Hour - 6.f) * 15.f;
		Light->SetWorldRotation(FRotator(-SunElevation, Yaw, 0.f));
		const float Day = SmoothStep(-3.f, 8.f, SunElevation);
		Light->SetIntensity(SunIntensity * Day * (1.f - 0.6f * Rain));
		Light->SetVisibility(Day > 0.001f);
		// Atardecer anaranjado.
		const float Golden = SmoothStep(25.f, 3.f, SunElevation) * Day;
		Light->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.96f, 0.9f), FLinearColor(1.f, 0.55f, 0.28f), Golden));
	}

	const float MoonAmount = SmoothStep(0.05f, 0.6f, NightFactor);
	Moon->SetIntensity(MoonIlluminance * MoonAmount * (1.f - 0.5f * Rain) + Flash * 6.f);
	Moon->SetVisibility(MoonAmount > 0.001f || Flash > 0.f);

	if (ASkyLight* Sky = SkyLight.Get())
	{
		Sky->GetLightComponent()->SetIntensity(SkyIntensity * FMath::Lerp(1.f, 0.1f, NightFactor) * (1.f - 0.35f * Rain) + Flash * SkyIntensity * 2.f);
	}

	if (AExponentialHeightFog* FogActor = Fog.Get())
	{
		UExponentialHeightFogComponent* FogComp = FogActor->GetComponent();
		FogComp->SetFogDensity(FogDensity * (1.f + 0.9f * NightFactor + 2.2f * Rain));
		FLinearColor Color = FMath::Lerp(FogColor, FLinearColor(0.012f, 0.016f, 0.035f), NightFactor);
		Color = FMath::Lerp(Color, Color * 0.55f + FLinearColor(0.05f, 0.05f, 0.055f) * (1.f - NightFactor), Rain * 0.7f);
		FogComp->SetFogInscatteringColor(Color);
	}

	if (APostProcessVolume* PP = PostProcess.Get())
	{
		// De noche se deja oscurecer más la imagen (sin llegar a negro).
		PP->Settings.AutoExposureMinBrightness = FMath::Lerp(ExposureMin, -2.2f, NightFactor);
		PP->Settings.AutoExposureMaxBrightness = FMath::Lerp(ExposureMax, 0.6f, NightFactor);
	}
}

void AZSCEnvironment::UpdateWeather(float DeltaSeconds)
{
	if (bWeather)
	{
		WeatherTimer -= DeltaSeconds;
		if (WeatherTimer <= 0.f)
		{
			const bool bRainNow = FMath::FRand() < RainChance;
			RainTarget = bRainNow ? FMath::FRandRange(0.6f, 1.f) : 0.f;
			WeatherTimer = FMath::FRandRange(WeatherPeriod.X, WeatherPeriod.Y);
			UE_LOG(LogZSC, Log, TEXT("Clima: %s durante %.0f s."), bRainNow ? TEXT("lluvia") : TEXT("seco"), WeatherTimer);
		}
	}
	else
	{
		RainTarget = 0.f;
	}
	// La lluvia empieza y para poco a poco (unos 20 s).
	Rain = FMath::FInterpConstantTo(Rain, RainTarget, DeltaSeconds, 0.05f);

	if (Rain > 0.7f)
	{
		ThunderTimer -= DeltaSeconds;
		if (ThunderTimer <= 0.f)
		{
			StartThunder();
			ThunderTimer = FMath::FRandRange(15.f, 40.f);
		}
	}
}

void AZSCEnvironment::StartThunder()
{
	FlashTime = GetWorld()->GetTimeSeconds();
	// El trueno llega después del relámpago.
	GetWorldTimerManager().SetTimer(ThunderSoundTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this))
		{
			Audio->Play2D(this, EZSCSound::Thunder, 0.9f, FMath::FRandRange(0.85f, 1.1f));
		}
	}), FMath::FRandRange(0.6f, 2.5f), false);
}

UInstancedStaticMeshComponent* AZSCEnvironment::CreateRainBox()
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Cube || !RainMaterial)
	{
		return nullptr;
	}
	UInstancedStaticMeshComponent* Box = NewObject<UInstancedStaticMeshComponent>(this);
	Box->SetStaticMesh(Cube);
	Box->SetMaterial(0, RainMaterial);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCastShadow(false);
	Box->SetUsingAbsoluteLocation(true);
	Box->SetUsingAbsoluteRotation(true);
	// El material mueve las gotas fuera de sus límites originales: límites ampliados para que no se oculten.
	Box->SetBoundsScale(4.f);
	Box->SetupAttachment(RootComponent);
	Box->RegisterComponent();

	TArray<FTransform> Drops;
	Drops.Reserve(RainDrops);
	for (int32 Index = 0; Index < RainDrops; ++Index)
	{
		// Alturas repartidas: así los límites de la caja cubren toda la caída y no se recorta al mirar al frente.
		const FVector Location(FMath::FRandRange(-RainHalfSize, RainHalfSize), FMath::FRandRange(-RainHalfSize, RainHalfSize), FMath::FRandRange(0.f, RainHeight));
		// Cubo de 100 cm: gota de 1,6 cm de grosor y 60 cm de largo (estela).
		Drops.Add(FTransform(FRotator::ZeroRotator, Location, FVector(0.016f, 0.016f, 0.6f)));
	}
	Box->AddInstances(Drops, false);
	Box->SetVisibility(false);
	return Box;
}

void AZSCEnvironment::UpdateRain()
{
	UWorld* World = GetWorld();
	const int32 NumPlayers = UGameplayStatics::GetNumPlayerControllers(World);
	if (RainMaterial)
	{
		RainMaterial->SetScalarParameterValue(TEXT("Opacidad"), 0.45f * Rain);
	}

	// Comprobar cada 0,25 s si cada jugador está bajo techo.
	ShelterCheckTimer -= World->GetDeltaSeconds();
	const bool bCheckShelter = ShelterCheckTimer <= 0.f;
	if (bCheckShelter)
	{
		ShelterCheckTimer = 0.25f;
	}
	Sheltered.SetNum(NumPlayers);
	int32 ShelteredCount = 0;

	for (int32 Index = 0; Index < NumPlayers; ++Index)
	{
		const APlayerController* PC = UGameplayStatics::GetPlayerController(World, Index);
		if (!PC || !PC->PlayerCameraManager)
		{
			continue;
		}
		if (!RainBoxes.IsValidIndex(Index))
		{
			RainBoxes.SetNum(Index + 1);
		}
		if (!RainBoxes[Index])
		{
			RainBoxes[Index] = CreateRainBox();
		}
		UInstancedStaticMeshComponent* Box = RainBoxes[Index];
		const FVector Camera = PC->PlayerCameraManager->GetCameraLocation();
		if (bCheckShelter)
		{
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(ZSCLluviaTecho), false);
			Params.AddIgnoredActor(PC->GetPawn());
			const bool bWasSheltered = Sheltered[Index];
			Sheltered[Index] = World->LineTraceSingleByChannel(Hit, Camera, Camera + FVector(0.f, 0.f, 3000.f), ECC_Visibility, Params);
			if (Rain > 0.02f && Sheltered[Index] != bWasSheltered)
			{
				UE_LOG(LogZSC, Log, TEXT("Lluvia: jugador %d %s (%s)."), Index + 1,
					Sheltered[Index] ? TEXT("bajo techo") : TEXT("a cielo abierto"), *GetNameSafe(Hit.GetActor()));
			}
		}
		ShelteredCount += Sheltered[Index] ? 1 : 0;
		if (Box)
		{
			// La caja va con la cámara; las gotas caen desde arriba hasta debajo de ella.
			// Solo se mueve si se ve, y a saltos de 2 m: mover 2500 instancias obliga a subir
			// todos sus datos a la GPU (medido: ~7 ms por fotograma si se mueve siempre).
			const bool bVisible = Rain > 0.02f && !Sheltered[Index];
			if (bVisible)
			{
				const FVector Snapped = Camera.GridSnap(200.f) - FVector(0.f, 0.f, 200.f);
				if (!Box->GetComponentLocation().Equals(Snapped, 1.f))
				{
					Box->SetWorldLocation(Snapped);
				}
			}
			if (Box->IsVisible() != bVisible)
			{
				Box->SetVisibility(bVisible);
			}
		}
	}
	ShelteredFraction = NumPlayers > 0 ? static_cast<float>(ShelteredCount) / NumPlayers : 0.f;
}

void AZSCEnvironment::UpdateTension(float DeltaSeconds)
{
	TensionCheckTimer -= DeltaSeconds;
	if (TensionCheckTimer <= 0.f)
	{
		TensionCheckTimer = 0.5f;
		TensionTarget = 0.f;
		UWorld* World = GetWorld();
		TArray<FVector> Players;
		for (int32 Index = 0; Index < UGameplayStatics::GetNumPlayerControllers(World); ++Index)
		{
			const APlayerController* PC = UGameplayStatics::GetPlayerController(World, Index);
			const AZSCCharacter* Character = PC ? Cast<AZSCCharacter>(PC->GetPawn()) : nullptr;
			if (Character && !Character->IsDead())
			{
				Players.Add(Character->GetActorLocation());
			}
		}
		for (TActorIterator<AZSCZombie> It(World); It && TensionTarget < 1.f; ++It)
		{
			if (It->IsDead() || !It->IsChasing())
			{
				continue;
			}
			for (const FVector& Player : Players)
			{
				if (FVector::DistSquared(Player, It->GetActorLocation()) < FMath::Square(2500.f))
				{
					TensionTarget = 1.f;
					break;
				}
			}
		}
	}
	// Sube rápido al empezar la persecución y baja despacio al terminar.
	Tension = FMath::FInterpConstantTo(Tension, TensionTarget, DeltaSeconds, TensionTarget > Tension ? 0.8f : 0.12f);
}

void AZSCEnvironment::UpdateAudio()
{
	const UZSCAudioSubsystem* Audio = UZSCAudioSubsystem::Get(this);
	if (!Audio)
	{
		return;
	}
	const float Music = Audio->GetCategoryVolume(EZSCSoundCategory::Music);
	const float Ambience = Audio->GetCategoryVolume(EZSCSoundCategory::Ambience);
	auto SetVolume = [](UAudioComponent* Component, float Volume)
	{
		if (Component)
		{
			Component->SetVolumeMultiplier(FMath::Max(0.001f, Volume));
		}
	};
	SetVolume(WindLoop, Ambience * (0.3f + 0.25f * NightFactor) * (1.f - 0.4f * Rain));
	SetVolume(RainLoop, Ambience * 0.9f * Rain * (1.f - 0.5f * ShelteredFraction));
	SetVolume(MusicExplore, Music * 0.5f * (1.f - 0.75f * Tension));
	SetVolume(MusicTension, Music * 0.65f * Tension);
}

void AZSCEnvironment::DebugSetHour(float NewHour)
{
	Hour = FMath::Fmod(FMath::Max(0.f, NewHour), 24.f);
	UE_LOG(LogZSC, Log, TEXT("Ambiente: hora %.1f."), Hour);
}

void AZSCEnvironment::DebugSetRain(bool bRain)
{
	RainTarget = bRain ? 1.f : 0.f;
	Rain = RainTarget;
	WeatherTimer = WeatherPeriod.Y;
	ThunderTimer = 3.f;
	UE_LOG(LogZSC, Log, TEXT("Ambiente: lluvia %s."), bRain ? TEXT("sí") : TEXT("no"));
}
