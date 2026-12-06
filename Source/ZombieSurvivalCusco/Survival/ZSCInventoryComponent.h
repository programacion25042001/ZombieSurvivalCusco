// Zombie Survival Cusco - inventario de un jugador (uno por personaje).
// Casillas con pilas de objetos (botiquines, comida, agua, recursos). La munición va aparte,
// en la reserva de cada arma. El objeto seleccionado se usa con F / cruceta arriba y se
// puede dar al compañero más cercano con G / cruceta abajo.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ZSCItemTypes.h"
#include "ZSCInventoryComponent.generated.h"

class UZSCSurvivalComponent;

UCLASS(ClassGroup = (ZSC), meta = (BlueprintSpawnableComponent))
class ZOMBIESURVIVALCUSCO_API UZSCInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UZSCInventoryComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Añade objetos (apilando primero). Devuelve cuántos cupieron. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Inventario")
	int32 AddItem(EZSCItemType Type, int32 Count = 1);

	/** Quita objetos. Devuelve cuántos se quitaron. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Inventario")
	int32 RemoveItem(EZSCItemType Type, int32 Count = 1);

	UFUNCTION(BlueprintPure, Category = "ZSC|Inventario")
	int32 CountItem(EZSCItemType Type) const;

	/** Cuántos de este tipo caben todavía. */
	int32 GetFreeSpaceFor(EZSCItemType Type) const;

	/** Empieza a usar el objeto seleccionado (tarda UseTime segundos). */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Inventario")
	bool UseSelected();

	/** Usa un objeto concreto si lo tiene (comando de prueba). */
	bool UseItem(EZSCItemType Type);

	void CancelUse();
	UFUNCTION(BlueprintPure, Category = "ZSC|Inventario") bool IsUsingItem() const { return bUsing; }
	/** 0..1 del uso en curso (para la barra del HUD). */
	float GetUseProgress() const;
	EZSCItemType GetUsingType() const { return UsingType; }

	/** Cambia la casilla seleccionada a la siguiente/anterior con objetos. */
	UFUNCTION(BlueprintCallable, Category = "ZSC|Inventario")
	void CycleSelection(int32 Direction);

	/** Da una unidad del objeto seleccionado a otro inventario. */
	bool GiveSelectedTo(UZSCInventoryComponent* Other);

	const TArray<FZSCInventorySlot>& GetSlots() const { return Slots; }
	int32 GetSelectedIndex() const { return SelectedIndex; }

	/** Último aviso para el HUD ("+1 Botiquín", "Inventario lleno"...). */
	void Notify(const FString& Message);
	const FString& GetLastMessage() const { return LastMessage; }
	/** Segundos desde el último aviso. */
	float GetMessageAge() const;

	/** Al morir: cancela el uso. */
	void OnOwnerDied() { CancelUse(); }

protected:
	virtual void BeginPlay() override;

	/** Número de casillas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Inventario", meta = (ClampMin = "1", ClampMax = "12"))
	int32 NumSlots = 6;

	/** Objetos con los que empieza cada jugador. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Inventario")
	TArray<FZSCInventorySlot> StartingItems;

private:
	UZSCSurvivalComponent* GetSurvival() const;
	/** Comprueba si el objeto tendría efecto ahora (no gastar un botiquín con salud llena). */
	bool WouldHaveEffect(EZSCItemType Type, FString& OutReason) const;
	void FinishUse();
	void FixSelection();

	UPROPERTY(VisibleInstanceOnly, Category = "ZSC|Inventario")
	TArray<FZSCInventorySlot> Slots;

	int32 SelectedIndex = 0;
	bool bUsing = false;
	EZSCItemType UsingType = EZSCItemType::Medkit;
	double UseStartTime = 0.0;
	double UseEndTime = 0.0;
	FString LastMessage;
	double LastMessageTime = -1000.0;
};
