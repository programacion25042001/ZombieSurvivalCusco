// Zombie Survival Cusco - objetos de supervivencia del inventario.
// La munición no ocupa el inventario: va a la reserva de cada arma (UZSCWeaponComponent).

#pragma once

#include "CoreMinimal.h"
#include "ZSCItemTypes.generated.h"

UENUM(BlueprintType)
enum class EZSCItemType : uint8
{
	Medkit  UMETA(DisplayName = "Botiquín"),
	Bandage UMETA(DisplayName = "Venda"),
	Food    UMETA(DisplayName = "Comida enlatada"),
	Water   UMETA(DisplayName = "Botella de agua"),
	Scrap   UMETA(DisplayName = "Chatarra"),
	Cloth   UMETA(DisplayName = "Tela"),
	Fuel    UMETA(DisplayName = "Combustible"),
};

/** Datos de un tipo de objeto. Efectos instantáneos al usarlo (0 = no afecta). */
struct FZSCItemInfo
{
	const TCHAR* Name = TEXT("");
	int32 MaxStack = 1;
	float Health = 0.f;
	float Hunger = 0.f;
	float Thirst = 0.f;
	float Stamina = 0.f;
	/** Segundos que tarda en usarse (no se puede disparar ni correr mientras tanto). */
	float UseTime = 0.f;
	/** Recurso para misiones/fabricación: no se puede usar directamente. */
	bool bResource = false;
	FLinearColor Color = FLinearColor::White;
};

namespace ZSC
{
	inline constexpr int32 NumItemTypes = 7;

	inline const FZSCItemInfo& GetItemInfo(EZSCItemType Type)
	{
		static const FZSCItemInfo Infos[NumItemTypes] = {
			//  Nombre                  Pila  Salud Hambre Sed  Resist. Uso   Recurso Color
			{ TEXT("Botiquín"),          3,   60.f,  0.f,  0.f,  0.f,  2.0f, false, FLinearColor(0.8f, 0.05f, 0.05f) },
			{ TEXT("Venda"),             5,   20.f,  0.f,  0.f,  0.f,  1.0f, false, FLinearColor(0.85f, 0.8f, 0.7f) },
			{ TEXT("Comida enlatada"),   5,    5.f, 45.f,  0.f,  0.f,  1.5f, false, FLinearColor(0.7f, 0.45f, 0.1f) },
			{ TEXT("Botella de agua"),   5,    0.f,  0.f, 50.f, 20.f,  1.0f, false, FLinearColor(0.1f, 0.4f, 0.9f) },
			{ TEXT("Chatarra"),         20,    0.f,  0.f,  0.f,  0.f,  0.f,  true,  FLinearColor(0.35f, 0.35f, 0.38f) },
			{ TEXT("Tela"),             10,    0.f,  0.f,  0.f,  0.f,  0.f,  true,  FLinearColor(0.5f, 0.2f, 0.5f) },
			{ TEXT("Combustible"),       2,    0.f,  0.f,  0.f,  0.f,  0.f,  true,  FLinearColor(0.9f, 0.6f, 0.05f) },
		};
		const int32 Index = FMath::Clamp(static_cast<int32>(Type), 0, NumItemTypes - 1);
		return Infos[Index];
	}
}

/** Una casilla del inventario: tipo y cantidad (0 = vacía). */
USTRUCT(BlueprintType)
struct FZSCInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Inventario")
	EZSCItemType Type = EZSCItemType::Medkit;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZSC|Inventario", meta = (ClampMin = "0"))
	int32 Count = 0;

	bool IsEmpty() const { return Count <= 0; }
};
