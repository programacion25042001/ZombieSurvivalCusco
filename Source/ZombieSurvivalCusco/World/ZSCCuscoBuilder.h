// Zombie Survival Cusco - generador del Sector 1 del mapa: centro histórico.
//
// Construye con piezas básicas instanciadas (pocas llamadas de dibujo) una versión jugable
// inspirada en la distribución real del centro del Cusco: Plaza de Armas, Catedral, Compañía
// de Jesús, calles Triunfo/Hatun Rumiyoq, Loreto, Mantas, Plateros, Procuradores, Suecia,
// Cuesta del Almirante, Av. El Sol, mirador de San Cristóbal y Sacsayhuamán.
// No usa imágenes ni recursos de Google Maps: solo la referencia de la distribución urbana.
//
// Ejes locales del actor: +X = noreste (hacia la Catedral), +Y = sureste (hacia la Compañía).
// Escala reducida (~75 %) respecto a la ciudad real para mantener el rendimiento.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZSCCuscoBuilder.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;

/** Letrero de calle o lugar (el texto se crea al empezar la partida). */
USTRUCT()
struct FZSCCitySign
{
	GENERATED_BODY()

	UPROPERTY() FVector Location = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() FString Text;
	UPROPERTY() bool bDoubleSided = true;
};

UCLASS()
class ZOMBIESURVIVALCUSCO_API AZSCCuscoBuilder : public AActor
{
	GENERATED_BODY()

public:
	AZSCCuscoBuilder();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Altura del suelo caminable (cm, espacio local) en un punto: calles en pendiente, mirador, colinas. */
	static float GroundZ(float X, float Y);

	/** Vuelve a generar el sector (botón en el panel de detalles del editor). */
	UFUNCTION(CallInEditor, Category = "ZSC|Cusco")
	void Rebuild();

	int32 CountInstances() const;

protected:
	virtual void BeginPlay() override;

	/** Semilla de la variación (alturas, colores, piedras). */
	UPROPERTY(EditAnywhere, Category = "ZSC|Cusco")
	int32 Seed = 1534;

	UPROPERTY(VisibleAnywhere, Category = "ZSC|Cusco")
	TObjectPtr<USceneComponent> Root;

	/** Una malla instanciada por tipo de pieza (material + forma). */
	UPROPERTY(VisibleAnywhere, Category = "ZSC|Cusco")
	TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Parts;

	UPROPERTY()
	TArray<FZSCCitySign> Signs;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

private:
	void ApplyMaterials();
	void SpawnSigns();

	friend struct FZSCCityGen;
};
