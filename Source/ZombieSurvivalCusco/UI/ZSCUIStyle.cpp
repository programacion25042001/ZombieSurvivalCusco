// Zombie Survival Cusco - estilo común de la interfaz.

#include "ZSCUIStyle.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/HUD.h"

UFont* ZSCUI::Font()
{
	return GEngine ? GEngine->GetLargeFont() : nullptr;
}

FVector2D ZSCUI::Measure(AHUD* HUD, const FString& Text, float Scale)
{
	float W = 0.f, H = 0.f;
	if (HUD)
	{
		HUD->GetTextSize(Text, W, H, Font(), Scale);
	}
	return FVector2D(W, H);
}

void ZSCUI::Text(AHUD* HUD, const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bShadow)
{
	if (bShadow)
	{
		HUD->DrawText(Text, FLinearColor(0.f, 0.f, 0.f, 0.85f * Color.A), X + 2.f, Y + 2.f, Font(), Scale);
	}
	HUD->DrawText(Text, Color, X, Y, Font(), Scale);
}

void ZSCUI::Panel(AHUD* HUD, float X, float Y, float W, float H, float Alpha)
{
	HUD->DrawRect(FLinearColor(0.01f, 0.01f, 0.015f, Alpha), X, Y, W, H);
}

void ZSCUI::Frame(AHUD* HUD, float X, float Y, float W, float H, const FLinearColor& Color, float T)
{
	HUD->DrawRect(Color, X, Y, W, T);
	HUD->DrawRect(Color, X, Y + H - T, W, T);
	HUD->DrawRect(Color, X, Y, T, H);
	HUD->DrawRect(Color, X + W - T, Y, T, H);
}

float ZSCUI::MenuList(AHUD* HUD, const TArray<FZSCMenuItem>& Items, int32 Selected, float X, float Y, float W, float Scale, TArray<FBox2D>* OutRects)
{
	const float RowH = 56.f * Scale;
	const float Gap = 6.f * Scale;
	if (OutRects)
	{
		OutRects->Reset();
	}
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FZSCMenuItem& Item = Items[Index];
		const float RowY = Y + Index * (RowH + Gap);
		const bool bSelected = Index == Selected;
		if (bSelected)
		{
			HUD->DrawRect(FLinearColor(0.55f, 0.05f, 0.04f, 0.55f), X, RowY, W, RowH);
			HUD->DrawRect(Gold, X, RowY, 5.f * Scale, RowH);
		}
		else
		{
			HUD->DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), X, RowY, W, RowH);
		}
		const float TextScale = 1.45f * Scale;
		const FVector2D LabelSize = Measure(HUD, Item.Label, TextScale);
		const float TextY = RowY + (RowH - LabelSize.Y) * 0.5f;
		Text(HUD, Item.Label, X + 22.f * Scale, TextY, bSelected ? FLinearColor::White : TextDim, TextScale);
		if (!Item.Value.IsEmpty())
		{
			const FString Value = Item.bAdjustable ? FString::Printf(TEXT("<  %s  >"), *Item.Value) : Item.Value;
			const FVector2D ValueSize = Measure(HUD, Value, TextScale);
			Text(HUD, Value, X + W - ValueSize.X - 18.f * Scale, TextY, bSelected ? Gold : FLinearColor(0.9f, 0.75f, 0.45f), TextScale);
		}
		if (OutRects)
		{
			OutRects->Add(FBox2D(FVector2D(X, RowY), FVector2D(X + W, RowY + RowH)));
		}
	}
	return Items.Num() * (RowH + Gap);
}

float ZSCUI::ControlsTable(AHUD* HUD, float X, float Y, float W, float Scale)
{
	static const TCHAR* Rows[][3] = {
		{ TEXT("Moverse"), TEXT("W A S D"), TEXT("Stick izquierdo") },
		{ TEXT("Mirar"), TEXT("Ratón"), TEXT("Stick derecho") },
		{ TEXT("Correr"), TEXT("Mayús izquierda"), TEXT("Pulsar stick izquierdo") },
		{ TEXT("Agacharse"), TEXT("Ctrl izquierdo"), TEXT("B / Círculo") },
		{ TEXT("Saltar"), TEXT("Espacio"), TEXT("A / Cruz") },
		{ TEXT("Apuntar"), TEXT("Clic derecho"), TEXT("Gatillo izquierdo") },
		{ TEXT("Disparar"), TEXT("Clic izquierdo"), TEXT("Gatillo derecho") },
		{ TEXT("Recargar"), TEXT("R"), TEXT("X / Cuadrado") },
		{ TEXT("Interactuar"), TEXT("E"), TEXT("Y / Triángulo") },
		{ TEXT("Cambiar de arma"), TEXT("Rueda  o  1 2 3"), TEXT("LB / RB") },
		{ TEXT("Usar objeto"), TEXT("F"), TEXT("Cruceta arriba") },
		{ TEXT("Elegir objeto"), TEXT("Q / Z"), TEXT("Cruceta izq. / der.") },
		{ TEXT("Dar objeto al compañero"), TEXT("G"), TEXT("Cruceta abajo") },
		{ TEXT("Pausa"), TEXT("Esc"), TEXT("Start / Options") },
	};
	const float RowH = 38.f * Scale;
	const float S = 1.05f * Scale;
	const float Col1 = X + W * 0.42f;
	const float Col2 = X + W * 0.70f;
	Text(HUD, TEXT("Acción"), X, Y, Gold, S);
	Text(HUD, TEXT("Teclado y ratón"), Col1, Y, Gold, S);
	Text(HUD, TEXT("Mando"), Col2, Y, Gold, S);
	HUD->DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.6f), X, Y + RowH - 4.f * Scale, W, 2.f);
	float RowY = Y + RowH + 4.f * Scale;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Rows); ++Index)
	{
		if (Index % 2 == 0)
		{
			HUD->DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.04f), X - 6.f * Scale, RowY - 2.f * Scale, W + 12.f * Scale, RowH);
		}
		Text(HUD, Rows[Index][0], X, RowY, FLinearColor::White, S);
		Text(HUD, Rows[Index][1], Col1, RowY, TextDim, S);
		Text(HUD, Rows[Index][2], Col2, RowY, TextDim, S);
		RowY += RowH;
	}
	return RowY - Y;
}
