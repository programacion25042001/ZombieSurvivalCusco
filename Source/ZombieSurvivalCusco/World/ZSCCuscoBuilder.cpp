// Zombie Survival Cusco - generador del Sector 1 (centro histórico del Cusco).
//
// Plano del sector (cm, ejes locales: +X noreste, +Y sureste; plaza en el origen):
//
//   Sacsayhuamán (explanada z 2400 y tres terrazas en zigzag)          Y -25000 .. -18000
//   Ladera con eucaliptos  |  Mirador de San Cristóbal (z 800)         Y -18000 .. -11000
//   Manzanas: Plateros, Procuradores, Suecia (escaleras), Cuesta       Y -11000 .. -6200
//   Espaderos | PLAZA DE ARMAS (80 x 100 m) | Catedral, Triunfo        Y  -6200 ..  6200
//   Mantas, Mercado | Loreto | Compañía | Av. El Sol | Hatun Rumiyoq   Y   6200 .. 14000
//
// Todas las piezas son mallas básicas de Unreal (cubo, cilindro, esfera, cono) con el
// material propio M_ZSC_Ciudad (color y rugosidad por tipo de pieza).

#include "ZSCCuscoBuilder.h"
#include "ZombieSurvivalCusco.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	enum class EMeshShape : uint8 { Cube, Cylinder, Sphere, Cone };

	// Tipos de pieza. El orden coincide con PartSpecs.
	enum EP : uint8
	{
		Street, Paving, PavingCyl, Grass, Hedge,
		WallWhite, WallCream, WallOchre, InkaStone, ChurchStone, ChurchCyl, ChurchSphere, ChurchCone,
		RoofTile, WoodBlue, Wood, Dark, Metal, MetalCyl, Lantern,
		CarRed, CarWhite, CarYellow, CarRust, Tire, Glass,
		Foliage, Trunk, Mountain, Gold, GoldCube, Water, Barrel, Steps, Invisible,
		NumParts
	};

	struct FPartSpec
	{
		const TCHAR* Name;
		EMeshShape Shape;
		FLinearColor Color;
		float Roughness;
		bool bCollision;
		bool bShadow;
		/** Distancia (cm) a la que deja de dibujarse (0 = siempre). */
		float CullDistance;
	};

	const FPartSpec PartSpecs[NumParts] = {
		{ TEXT("Calle"),          EMeshShape::Cube,     FLinearColor(0.20f, 0.19f, 0.18f), 0.95f, true,  true,  0.f },
		{ TEXT("Losas"),          EMeshShape::Cube,     FLinearColor(0.50f, 0.47f, 0.42f), 0.85f, true,  true,  0.f },
		{ TEXT("LosasCil"),       EMeshShape::Cylinder, FLinearColor(0.50f, 0.47f, 0.42f), 0.85f, true,  true,  0.f },
		{ TEXT("Cesped"),         EMeshShape::Cube,     FLinearColor(0.17f, 0.30f, 0.10f), 0.95f, true,  true,  0.f },
		{ TEXT("Seto"),           EMeshShape::Cube,     FLinearColor(0.07f, 0.20f, 0.05f), 0.95f, true,  true,  15000.f },
		{ TEXT("MuroBlanco"),     EMeshShape::Cube,     FLinearColor(0.84f, 0.82f, 0.76f), 0.90f, true,  true,  0.f },
		{ TEXT("MuroCrema"),      EMeshShape::Cube,     FLinearColor(0.80f, 0.70f, 0.52f), 0.90f, true,  true,  0.f },
		{ TEXT("MuroOcre"),       EMeshShape::Cube,     FLinearColor(0.72f, 0.48f, 0.26f), 0.90f, true,  true,  0.f },
		{ TEXT("PiedraInca"),     EMeshShape::Cube,     FLinearColor(0.35f, 0.35f, 0.31f), 0.95f, true,  true,  0.f },
		{ TEXT("PiedraIglesia"),  EMeshShape::Cube,     FLinearColor(0.47f, 0.35f, 0.28f), 0.90f, true,  true,  0.f },
		{ TEXT("PiedraIglesiaC"), EMeshShape::Cylinder, FLinearColor(0.47f, 0.35f, 0.28f), 0.90f, true,  true,  0.f },
		{ TEXT("PiedraIglesiaE"), EMeshShape::Sphere,   FLinearColor(0.47f, 0.35f, 0.28f), 0.90f, true,  true,  0.f },
		{ TEXT("PiedraIglesiaK"), EMeshShape::Cone,     FLinearColor(0.47f, 0.35f, 0.28f), 0.90f, true,  true,  0.f },
		{ TEXT("Tejas"),          EMeshShape::Cube,     FLinearColor(0.48f, 0.19f, 0.10f), 0.80f, true,  true,  0.f },
		{ TEXT("MaderaAzul"),     EMeshShape::Cube,     FLinearColor(0.07f, 0.20f, 0.48f), 0.70f, true,  true,  12000.f },
		{ TEXT("Madera"),         EMeshShape::Cube,     FLinearColor(0.30f, 0.18f, 0.09f), 0.80f, true,  true,  12000.f },
		{ TEXT("Oscuro"),         EMeshShape::Cube,     FLinearColor(0.03f, 0.03f, 0.035f), 0.40f, false, false, 12000.f },
		{ TEXT("Metal"),          EMeshShape::Cube,     FLinearColor(0.06f, 0.06f, 0.06f), 0.50f, true,  true,  10000.f },
		{ TEXT("MetalCil"),       EMeshShape::Cylinder, FLinearColor(0.06f, 0.06f, 0.06f), 0.50f, true,  true,  10000.f },
		{ TEXT("Farol"),          EMeshShape::Cube,     FLinearColor(1.00f, 0.82f, 0.45f), 0.30f, false, false, 10000.f },
		{ TEXT("AutoRojo"),       EMeshShape::Cube,     FLinearColor(0.45f, 0.05f, 0.04f), 0.40f, true,  true,  15000.f },
		{ TEXT("AutoBlanco"),     EMeshShape::Cube,     FLinearColor(0.78f, 0.78f, 0.76f), 0.40f, true,  true,  15000.f },
		{ TEXT("AutoAmarillo"),   EMeshShape::Cube,     FLinearColor(0.82f, 0.60f, 0.05f), 0.40f, true,  true,  15000.f },
		{ TEXT("AutoOxido"),      EMeshShape::Cube,     FLinearColor(0.30f, 0.15f, 0.07f), 0.85f, true,  true,  15000.f },
		{ TEXT("Llanta"),         EMeshShape::Cylinder, FLinearColor(0.03f, 0.03f, 0.03f), 0.90f, true,  true,  8000.f },
		{ TEXT("Vidrio"),         EMeshShape::Cube,     FLinearColor(0.04f, 0.06f, 0.08f), 0.15f, true,  true,  15000.f },
		{ TEXT("Follaje"),        EMeshShape::Sphere,   FLinearColor(0.09f, 0.24f, 0.07f), 0.95f, false, true,  0.f },
		{ TEXT("Tronco"),         EMeshShape::Cylinder, FLinearColor(0.25f, 0.16f, 0.09f), 0.95f, true,  true,  0.f },
		{ TEXT("Montana"),        EMeshShape::Sphere,   FLinearColor(0.27f, 0.26f, 0.16f), 1.00f, false, false, 0.f },
		{ TEXT("Oro"),            EMeshShape::Cylinder, FLinearColor(0.75f, 0.55f, 0.15f), 0.30f, true,  true,  10000.f },
		{ TEXT("OroCubo"),        EMeshShape::Cube,     FLinearColor(0.75f, 0.55f, 0.15f), 0.30f, true,  true,  10000.f },
		{ TEXT("Agua"),           EMeshShape::Cylinder, FLinearColor(0.07f, 0.20f, 0.28f), 0.05f, true,  false, 0.f },
		{ TEXT("Barril"),         EMeshShape::Cylinder, FLinearColor(0.34f, 0.14f, 0.06f), 0.80f, true,  true,  8000.f },
		{ TEXT("Escalones"),      EMeshShape::Cube,     FLinearColor(0.46f, 0.43f, 0.38f), 0.90f, false, true,  0.f },
		{ TEXT("Invisible"),      EMeshShape::Cube,     FLinearColor(1.f, 0.f, 1.f),       1.00f, true,  false, 0.f },
	};

	enum class EFace : uint8 { PX, NX, PY, NY };

	/** Datos de una fachada de un rectángulo: normal hacia la calle y eje a lo largo. */
	struct FFaceInfo
	{
		FVector2D N;
		FVector2D U;
		float Plane;
		float UMin;
		float UMax;
		float Depth;
	};

	FFaceInfo GetFace(const FBox2D& R, EFace F)
	{
		const float MinX = float(R.Min.X), MinY = float(R.Min.Y), MaxX = float(R.Max.X), MaxY = float(R.Max.Y);
		switch (F)
		{
		case EFace::PX: return { FVector2D(1, 0), FVector2D(0, 1), MaxX, MinY, MaxY, MaxX - MinX };
		case EFace::NX: return { FVector2D(-1, 0), FVector2D(0, 1), MinX, MinY, MaxY, MaxX - MinX };
		case EFace::PY: return { FVector2D(0, 1), FVector2D(1, 0), MaxY, MinX, MaxX, MaxY - MinY };
		default:        return { FVector2D(0, -1), FVector2D(1, 0), MinY, MinX, MaxX, MaxY - MinY };
		}
	}

	/** Punto en la fachada: T a lo largo (coordenada absoluta), Out hacia fuera (negativo = hacia dentro). */
	FVector2D FacePt(const FFaceInfo& F, float T, float Out)
	{
		FVector2D P = F.U * T;
		if (F.N.X != 0.f)
		{
			P.X = F.Plane + F.N.X * Out;
		}
		else
		{
			P.Y = F.Plane + F.N.Y * Out;
		}
		return P;
	}

	FBox2D MakeRect(float X0, float Y0, float X1, float Y1)
	{
		return FBox2D(FVector2D(FMath::Min(X0, X1), FMath::Min(Y0, Y1)), FVector2D(FMath::Max(X0, X1), FMath::Max(Y0, Y1)));
	}

	enum EBuildingFlags : uint32
	{
		BF_Arcade  = 1,  // portal con columnas en planta baja
		BF_Balcony = 2,  // balcones cusqueños de madera azul
		BF_Hollow  = 4,  // explorable: paredes, puerta abierta, interior vacío
		BF_NoRoof  = 8,
		BF_NoDecor = 16,
	};

	// Alturas de las calles en pendiente (ver GroundZ).
	constexpr float TriunfoTop = 700.f;   // Calle Triunfo / Hatun Rumiyoq, sube hacia San Blas
	constexpr float CuestaTop = 600.f;    // Cuesta del Almirante
	constexpr float MiradorZ = 800.f;     // Mirador de San Cristóbal
	constexpr float EsplanadaZ = 2400.f;  // Explanada de Sacsayhuamán
}

/** Generador: acumula instancias por pieza y las vuelca en las mallas del actor. */
struct FZSCCityGen
{
	AZSCCuscoBuilder& Owner;
	FRandomStream Rng;
	TArray<TArray<FTransform>> Inst;

	FZSCCityGen(AZSCCuscoBuilder& InOwner, int32 Seed) : Owner(InOwner), Rng(Seed)
	{
		Inst.SetNum(NumParts);
	}

	// ---------- Primitivas ----------

	void Box(EP P, const FVector& Center, const FVector& Size, const FRotator& Rot = FRotator::ZeroRotator)
	{
		Inst[P].Add(FTransform(Rot, Center, Size / 100.f));
	}

	void MinMax(EP P, const FVector& A, const FVector& B)
	{
		const FVector Min = A.ComponentMin(B);
		const FVector Max = A.ComponentMax(B);
		Box(P, (Min + Max) * 0.5f, Max - Min);
	}

	void Cyl(EP P, const FVector& BaseCenter, float Radius, float Height, const FRotator& Rot = FRotator::ZeroRotator)
	{
		Inst[P].Add(FTransform(Rot, BaseCenter + FVector(0, 0, Height * 0.5f), FVector(Radius / 50.f, Radius / 50.f, Height / 100.f)));
	}

	void Sphere(EP P, const FVector& Center, const FVector& Radii)
	{
		Inst[P].Add(FTransform(FRotator::ZeroRotator, Center, Radii / 50.f));
	}

	/** Pieza en coordenadas de un objeto (coche, etc.). */
	void Local(EP P, const FTransform& Parent, const FVector& Loc, const FVector& Size, const FRotator& Rot = FRotator::ZeroRotator)
	{
		Inst[P].Add(FTransform(Rot, Loc, Size / 100.f) * Parent);
	}

	/** Losa inclinada de A a B (cara superior sobre la línea A-B). */
	void Ramp(EP P, const FVector& A, const FVector& B, float Width, float Thickness)
	{
		const FVector Dir = B - A;
		const FRotator Rot = Dir.Rotation();
		const FVector Up = Rot.RotateVector(FVector::UpVector);
		const FVector Center = (A + B) * 0.5f - Up * (Thickness * 0.5f);
		Box(P, Center, FVector(Dir.Size() + 4.f, Width, Thickness), Rot);
	}

	/** Escalera: peldaños visibles sin colisión + rampa invisible (caminable por jugadores y zombis). */
	void Stairs(const FVector& A, const FVector& B, float Width)
	{
		const float Rise = B.Z - A.Z;
		const int32 Num = FMath::Max(1, FMath::CeilToInt(FMath::Abs(Rise) / 18.f));
		const FVector2D Dir2D = FVector2D(B - A);
		const float Run = Dir2D.Size() / Num;
		const FVector2D U = Dir2D.GetSafeNormal();
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X));
		const float LowZ = FMath::Min(A.Z, B.Z) - 60.f;
		for (int32 I = 0; I < Num; ++I)
		{
			const float Top = A.Z + Rise * (I + 1) / Num;
			const FVector2D C = FVector2D(A) + U * (Run * (I + 0.5f));
			Box(Steps, FVector(C, (Top + LowZ) * 0.5f), FVector(Run + 1.f, Width, Top - LowZ), FRotator(0, Yaw, 0));
		}
		Ramp(Invisible, A, B, Width, 40.f);
	}

	/** Muro inca: hileras de piedras de tamaños irregulares entre A y B. */
	void InkaWall(const FVector2D& A, const FVector2D& B, float ZBase, float Height, float Thickness, float MinLen = 90.f, float MaxLen = 220.f, float MinCourse = 70.f, float MaxCourse = 130.f)
	{
		const FVector2D Dir = B - A;
		const float Len = Dir.Size();
		if (Len < 1.f || Height <= 0.f)
		{
			return;
		}
		const FVector2D U = Dir / Len;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X));
		float Z = ZBase;
		int32 Course = 0;
		while (Z < ZBase + Height - 5.f)
		{
			// Hileras más bajas arriba (como en los muros incas).
			float CourseH = Rng.FRandRange(MinCourse, MaxCourse) * (Course == 0 ? 1.25f : 1.f);
			CourseH = FMath::Min(CourseH, ZBase + Height - Z);
			float T = Course % 2 == 0 ? 0.f : -Rng.FRandRange(20.f, MinLen * 0.5f);
			while (T < Len)
			{
				const float StoneLen = Rng.FRandRange(MinLen, MaxLen);
				const float T0 = FMath::Max(T, 0.f);
				const float T1 = FMath::Min(T + StoneLen, Len);
				if (T1 - T0 > 10.f)
				{
					const FVector2D C = A + U * ((T0 + T1) * 0.5f);
					const float Bulge = Rng.FRandRange(-4.f, 4.f);
					Box(InkaStone, FVector(C + FVector2D(-U.Y, U.X) * Bulge, Z + CourseH * 0.5f),
						FVector(T1 - T0 - 3.f, Thickness + Rng.FRandRange(-6.f, 6.f), CourseH - 3.f), FRotator(0, Yaw + Rng.FRandRange(-0.8f, 0.8f), 0));
				}
				T += StoneLen;
			}
			Z += CourseH;
			++Course;
		}
	}

	/** Losa en una fachada: a lo largo [A,B], hacia dentro [In0,In1] desde el plano, altura [Z0,Z1]. */
	void FaceSlab(EP P, const FFaceInfo& F, float A, float B, float In0, float In1, float Z0, float Z1)
	{
		const FVector2D P0 = FacePt(F, A, -In0);
		const FVector2D P1 = FacePt(F, B, -In1);
		MinMax(P, FVector(P0, Z0), FVector(P1, Z1));
	}

	/** Caja orientada a una fachada (tamaño a lo largo, hacia fuera y en altura). */
	void FaceBox(EP P, const FFaceInfo& F, float T, float Out, float Z, float SizeU, float SizeN, float SizeZ)
	{
		const FVector2D C = FacePt(F, T, Out);
		const FVector Size = F.U.X != 0.f ? FVector(SizeU, SizeN, SizeZ) : FVector(SizeN, SizeU, SizeZ);
		Box(P, FVector(C, Z), Size);
	}

	// ---------- Edificios ----------

	void GableRoof(const FBox2D& R, const FFaceInfo& F, float ZTop, EP WallPart)
	{
		const float Slope = 16.f;
		const float Tan = FMath::Tan(FMath::DegreesToRadians(Slope));
		const float Cos = FMath::Cos(FMath::DegreesToRadians(Slope));
		const float D = F.Depth;
		const float W = F.UMax - F.UMin;
		const float Over = 45.f;
		const float Ridge = D * 0.5f * Tan;
		const FVector2D Center = R.GetCenter();

		// Volumen bajo el tejado (tapa los hastiales).
		const FVector AtticSize = F.U.X != 0.f ? FVector(W, D * 0.55f, Ridge * 0.55f) : FVector(D * 0.55f, W, Ridge * 0.55f);
		Box(WallPart, FVector(Center, ZTop + Ridge * 0.275f), AtticSize);

		for (const float Side : { 1.f, -1.f })
		{
			const FVector2D Out = F.N * Side;
			const float Mid = D * 0.25f + Over * 0.5f;
			const FVector2D C = Center + Out * Mid;
			const float Z = ZTop + Ridge - Mid * Tan;
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Out.Y, -Out.X));
			Box(RoofTile, FVector(C, Z), FVector((D * 0.5f + Over) / Cos, W + Over * 2.f, 22.f), FRotator(Slope, Yaw, 0));
		}
		const FVector RidgeSize = F.U.X != 0.f ? FVector(W + Over * 2.f, 40.f, 22.f) : FVector(40.f, W + Over * 2.f, 22.f);
		Box(RoofTile, FVector(Center, ZTop + Ridge + 4.f), RidgeSize);
	}

	/**
	 * Edificio colonial: cuerpo, tejado a dos aguas, ventanas, puertas y balcones en la fachada FaceDir.
	 * BF_Hollow: paredes con puerta abierta (explorable). DoorT: posición de la puerta a lo largo de la fachada.
	 */
	void Building(const FBox2D& R, float Base, float H, EP Wall, EFace FaceDir, uint32 Flags, float InkaH = 0.f, float DoorT = -1.f, float DoorW = 240.f)
	{
		const FFaceInfo F = GetFace(R, FaceDir);
		const float W = F.UMax - F.UMin;
		if (DoorT < 0.f)
		{
			DoorT = (F.UMin + F.UMax) * 0.5f;
		}
		const float DoorH = 300.f;
		const float GH = 450.f;  // altura del portal
		const float AD = 380.f;  // profundidad del portal
		const bool bArcade = (Flags & BF_Arcade) != 0;
		const bool bHollow = (Flags & BF_Hollow) != 0;

		if (bHollow)
		{
			const float T = 30.f;
			const float Z0 = Base - 300.f;
			for (const EFace Side : { EFace::PX, EFace::NX, EFace::PY, EFace::NY })
			{
				const FFaceInfo S = GetFace(R, Side);
				if (Side == FaceDir)
				{
					FaceSlab(Wall, S, S.UMin, DoorT - DoorW * 0.5f, 0.f, T, Z0, Base + H);
					FaceSlab(Wall, S, DoorT + DoorW * 0.5f, S.UMax, 0.f, T, Z0, Base + H);
					FaceSlab(Wall, S, DoorT - DoorW * 0.5f, DoorT + DoorW * 0.5f, 0.f, T, Base + DoorH, Base + H);
					FaceSlab(Wall, S, DoorT - DoorW * 0.5f, DoorT + DoorW * 0.5f, 0.f, T, Z0, Base - 2.f);
				}
				else
				{
					FaceSlab(Wall, S, S.UMin, S.UMax, 0.f, T, Z0, Base + H);
				}
			}
			MinMax(Paving, FVector(R.Min, Base - 20.f), FVector(R.Max, Base + 3.f));
			MinMax(Wall, FVector(R.Min, Base + H - 25.f), FVector(R.Max, Base + H));
		}
		else if (bArcade)
		{
			MinMax(Wall, FVector(R.Min, Base + GH), FVector(R.Max, Base + H));
			FaceSlab(Wall, F, F.UMin, F.UMax, AD, F.Depth, Base - 300.f, Base + GH);
			FaceSlab(Paving, F, F.UMin, F.UMax, 0.f, AD, Base - 20.f, Base + 3.f);
			const int32 Cols = FMath::Max(2, FMath::RoundToInt(W / 400.f));
			for (int32 K = 0; K <= Cols; ++K)
			{
				const float TCol = F.UMin + 30.f + (W - 60.f) * K / Cols;
				Cyl(ChurchCyl, FVector(FacePt(F, TCol, -35.f), Base), 28.f, GH);
				FaceBox(ChurchStone, F, TCol, -35.f, Base + 15.f, 70.f, 70.f, 30.f);
			}
			// Puertas de las tiendas al fondo del portal.
			for (int32 K = 0; K < Cols; ++K)
			{
				const float TDoor = F.UMin + 30.f + (W - 60.f) * (K + 0.5f) / Cols;
				FaceBox(Dark, F, TDoor, -AD + 5.f, Base + 130.f, 150.f, 10.f, 260.f);
			}
		}
		else
		{
			MinMax(Wall, FVector(R.Min, Base - 300.f), FVector(R.Max, Base + H));
		}

		if (!(Flags & BF_NoRoof))
		{
			GableRoof(R, F, Base + H, Wall);
		}
		if (InkaH > 0.f)
		{
			InkaWall(FacePt(F, F.UMin, 18.f), FacePt(F, F.UMax, 18.f), Base - 40.f, InkaH + 40.f, 44.f);
		}
		if (Flags & BF_NoDecor)
		{
			return;
		}

		// Fachada: ventanas, puertas y balcones por planta.
		const int32 Floors = FMath::Max(1, FMath::FloorToInt(H / 380.f));
		const float FloorH = H / Floors;
		const int32 Bays = FMath::Max(1, FMath::FloorToInt(W / 380.f));
		const int32 DoorBay = Bays / 2;
		for (int32 Floor = 0; Floor < Floors; ++Floor)
		{
			const float Z0 = Base + Floor * FloorH;
			if (Floor == 0 && bArcade)
			{
				continue;
			}
			if (Floor == 0 && InkaH > 250.f)
			{
				continue; // muro inca completo en planta baja
			}
			for (int32 Bay = 0; Bay < Bays; ++Bay)
			{
				const float T = F.UMin + W * (Bay + 0.5f) / Bays;
				if (Floor == 0)
				{
					if (bHollow && FMath::Abs(T - DoorT) < DoorW)
					{
						continue;
					}
					if (!bHollow && Bay == DoorBay)
					{
						FaceBox(Dark, F, T, 5.f, Base + 130.f, 150.f, 10.f, 260.f);
						FaceBox(WoodBlue, F, T, 4.f, Base + 268.f, 170.f, 12.f, 16.f);
						continue;
					}
				}
				FaceBox(Dark, F, T, 5.f, Z0 + FloorH * 0.55f, 110.f, 10.f, 150.f);
				if (Floor == 1 && (Flags & BF_Balcony) && Bay % 2 == 0)
				{
					// Balcón cerrado de madera (típico del Cusco colonial).
					FaceBox(WoodBlue, F, T, 42.f, Z0 + 140.f, 190.f, 80.f, 150.f);
					FaceBox(RoofTile, F, T, 48.f, Z0 + 222.f, 210.f, 96.f, 12.f);
				}
			}
		}
	}

	/** Llena una fachada de manzana con casas contiguas entre A y B (a lo largo). */
	void Frontage(const FBox2D& Block, EFace FaceDir, float A, float B, float Depth, uint32 Flags = 0, float InkaH = 0.f, float BalconyChance = 0.45f)
	{
		const FFaceInfo F = GetFace(Block, FaceDir);
		static const float Heights[] = { 700.f, 780.f, 880.f, 1000.f, 1150.f };
		float T = A;
		while (T < B - 1.f)
		{
			float W = Rng.FRandRange(900.f, 1500.f);
			if (B - (T + W) < 700.f)
			{
				W = B - T;
			}
			const FVector2D P0 = FacePt(F, T, 0.f);
			const FVector2D P1 = FacePt(F, T + W, -Depth);
			const FBox2D Lot = MakeRect(P0.X, P0.Y, P1.X, P1.Y);
			const float H = Heights[Rng.RandRange(0, int32(UE_ARRAY_COUNT(Heights)) - 1)];
			const float Pick = Rng.FRand();
			const EP Wall = Pick < 0.6f ? WallWhite : (Pick < 0.85f ? WallCream : WallOchre);
			const FVector2D StreetPt = FacePt(F, T + W * 0.5f, 300.f);
			const float BaseZ = AZSCCuscoBuilder::GroundZ(StreetPt.X, StreetPt.Y);
			const uint32 LotFlags = Flags | (Rng.FRand() < BalconyChance ? BF_Balcony : 0);
			Building(Lot, BaseZ, H, Wall, FaceDir, LotFlags, InkaH);
			T += W;
		}
	}

	// ---------- Mobiliario urbano ----------

	void Lamp(float X, float Y)
	{
		const float Z = AZSCCuscoBuilder::GroundZ(X, Y);
		Cyl(MetalCyl, FVector(X, Y, Z), 7.f, 380.f);
		Cyl(MetalCyl, FVector(X, Y, Z), 16.f, 40.f);
		Box(Lantern, FVector(X, Y, Z + 404.f), FVector(32.f, 32.f, 46.f));
		Box(Metal, FVector(X, Y, Z + 430.f), FVector(44.f, 44.f, 8.f));
	}

	void Tree(float X, float Y, float Scale = 1.f, bool bEucalyptus = false)
	{
		const float Z = AZSCCuscoBuilder::GroundZ(X, Y);
		const float TrunkH = (bEucalyptus ? 900.f : 320.f) * Scale;
		Cyl(Trunk, FVector(X, Y, Z - 20.f), (bEucalyptus ? 22.f : 20.f) * Scale, TrunkH + 20.f);
		const float R = Rng.FRandRange(170.f, 240.f) * Scale;
		Sphere(Foliage, FVector(X, Y, Z + TrunkH + R * 0.5f), bEucalyptus ? FVector(R * 0.8f, R * 0.8f, R * 1.8f) : FVector(R, R, R * 0.85f));
	}

	void Bench(float X, float Y, float Yaw)
	{
		const FTransform T(FRotator(0, Yaw, 0), FVector(X, Y, AZSCCuscoBuilder::GroundZ(X, Y)));
		Local(Wood, T, FVector(0, 0, 45), FVector(180, 50, 8));
		Local(Wood, T, FVector(0, -22, 75), FVector(180, 6, 50));
		Local(Metal, T, FVector(-80, 0, 22), FVector(6, 50, 44));
		Local(Metal, T, FVector(80, 0, 22), FVector(6, 50, 44));
	}

	/** Vehículo abandonado (opcionalmente volcado). Tipo 1 = combi (minibús). */
	void Car(float X, float Y, float Yaw, EP Color, bool bOverturned = false, int32 Type = 0)
	{
		const float Z = AZSCCuscoBuilder::GroundZ(X, Y) + (bOverturned ? (Type == 1 ? 250.f : 160.f) : 0.f);
		const FTransform T(FRotator(0, Yaw, bOverturned ? 180.f : 0.f), FVector(X, Y, Z));
		const FRotator Wheel(0, 0, 90);
		if (Type == 1)
		{
			Local(Color, T, FVector(0, 0, 135), FVector(600, 210, 170));
			Local(Glass, T, FVector(10, 0, 175), FVector(560, 214, 55));
			Local(Glass, T, FVector(296, 0, 160), FVector(12, 190, 80));
			for (const float WX : { -200.f, 200.f })
			{
				for (const float WY : { -95.f, 95.f })
				{
					Local(Tire, T, FVector(WX, WY, 38), FVector(76, 76, 24), Wheel);
				}
			}
			return;
		}
		Local(Color, T, FVector(0, 0, 58), FVector(430, 180, 62));
		Local(Glass, T, FVector(-25, 0, 112), FVector(230, 166, 48));
		Local(Color, T, FVector(-25, 0, 140), FVector(225, 168, 10));
		for (const float WX : { -140.f, 140.f })
		{
			for (const float WY : { -84.f, 84.f })
			{
				Local(Tire, T, FVector(WX, WY, 33), FVector(66, 66, 22), Wheel);
			}
		}
	}

	void Crates(float X, float Y, int32 Count)
	{
		const float Z = AZSCCuscoBuilder::GroundZ(X, Y);
		for (int32 I = 0; I < Count; ++I)
		{
			const float S = Rng.FRandRange(80.f, 120.f);
			const FVector2D Off(Rng.FRandRange(-150.f, 150.f), Rng.FRandRange(-150.f, 150.f));
			const int32 Stack = Rng.RandRange(1, 2);
			for (int32 L = 0; L < Stack; ++L)
			{
				Box(Wood, FVector(X + Off.X, Y + Off.Y, Z + S * (L + 0.5f)), FVector(S, S, S), FRotator(0, Rng.FRandRange(-20.f, 20.f), 0));
			}
			if (Rng.FRand() < 0.5f)
			{
				Cyl(Barrel, FVector(X + Off.Y, Y - Off.X, Z), 32.f, 95.f);
			}
		}
	}

	void Railing(const FVector2D& A, const FVector2D& B, float Z)
	{
		const FVector2D Dir = B - A;
		const float Len = Dir.Size();
		const int32 Posts = FMath::Max(1, FMath::CeilToInt(Len / 250.f));
		for (int32 I = 0; I <= Posts; ++I)
		{
			const FVector2D P = A + Dir * (float(I) / Posts);
			Box(Metal, FVector(P, Z + 50.f), FVector(8.f, 8.f, 100.f));
		}
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
		Box(Metal, FVector((A + B) * 0.5f, Z + 100.f), FVector(Len, 8.f, 8.f), FRotator(0, Yaw, 0));
		Box(Metal, FVector((A + B) * 0.5f, Z + 55.f), FVector(Len, 5.f, 5.f), FRotator(0, Yaw, 0));
	}

	// ---------- Letreros ----------

	void SignPost(float X, float Y, float Yaw, const FString& Text)
	{
		const float Z = AZSCCuscoBuilder::GroundZ(X, Y);
		Cyl(MetalCyl, FVector(X, Y, Z), 6.f, 330.f);
		const float Width = FMath::Clamp(40.f + Text.Len() * 13.f, 160.f, 420.f);
		Box(WoodBlue, FVector(X, Y, Z + 300.f), FVector(10.f, Width, 48.f), FRotator(0, Yaw, 0));
		FZSCCitySign& Sign = Owner.Signs.AddDefaulted_GetRef();
		Sign.Location = FVector(X, Y, Z + 300.f);
		Sign.Yaw = Yaw;
		Sign.Text = Text;
		Sign.bDoubleSided = true;
	}

	void WallSign(float X, float Y, float Z, float Yaw, const FString& Text)
	{
		const float Width = FMath::Clamp(40.f + Text.Len() * 13.f, 160.f, 460.f);
		Box(WoodBlue, FVector(X, Y, Z), FVector(10.f, Width, 48.f), FRotator(0, Yaw, 0));
		FZSCCitySign& Sign = Owner.Signs.AddDefaulted_GetRef();
		Sign.Location = FVector(X, Y, Z);
		Sign.Yaw = Yaw;
		Sign.Text = Text;
		Sign.bDoubleSided = false;
	}

	// ---------- Sector ----------

	void BuildAll()
	{
		BuildGroundAndStreets();
		BuildPlaza();
		BuildCathedral();
		BuildCompania();
		BuildBlocks();
		BuildInteriors();
		BuildNorth();
		BuildSacsayhuaman();
		BuildProps();
		BuildSigns();
		BuildSurroundings();
	}

	void BuildGroundAndStreets()
	{
		// Suelo empedrado de toda la ciudad baja.
		MinMax(Street, FVector(-14000, -11000, -100), FVector(14000, 14000, 0));
		// Calles en pendiente.
		Ramp(Street, FVector(5200, 5400, 0), FVector(14000, 5400, TriunfoTop), 1600.f, 300.f);       // Triunfo / Hatun Rumiyoq
		Ramp(Street, FVector(5200, -5400, 0), FVector(14000, -5400, CuestaTop), 1600.f, 300.f);      // Cuesta del Almirante
		const float SanAgustinTop = GroundZ(9500.f, 5400.f);
		Ramp(Street, FVector(9500, 6200, SanAgustinTop), FVector(9500, 9500, 0), 1000.f, 300.f);     // San Agustín
		Stairs(FVector(4600, -6200, 0), FVector(4600, -11000, MiradorZ), 1200.f);                     // Calle Suecia (escaleras)
	}

	static float GroundZ(float X, float Y) { return AZSCCuscoBuilder::GroundZ(X, Y); }

	void BuildPlaza()
	{
		// Plaza de Armas: losas, cuatro jardines, pileta central.
		MinMax(Paving, FVector(-4000, -5000, 0), FVector(4000, 5000, 6));
		for (const float SX : { 1.f, -1.f })
		{
			for (const float SY : { 1.f, -1.f })
			{
				const FBox2D G = MakeRect(600 * SX, 900 * SY, 3400 * SX, 4300 * SY);
				MinMax(Grass, FVector(G.Min, 6), FVector(G.Max, 36));
				// Setos en los lados exteriores (los interiores quedan abiertos al paseo).
				const float OuterX = SX > 0 ? G.Max.X : G.Min.X;
				const float OuterY = SY > 0 ? G.Max.Y : G.Min.Y;
				MinMax(Hedge, FVector(OuterX - 15, G.Min.Y, 36), FVector(OuterX + 15, G.Max.Y, 90));
				MinMax(Hedge, FVector(G.Min.X, OuterY - 15, 36), FVector(G.Max.X, OuterY + 15, 90));
				Tree(OuterX - 300 * SX, OuterY - 300 * SY, 1.1f);
				Tree((G.Min.X + G.Max.X) * 0.5f, (G.Min.Y + G.Max.Y) * 0.5f, 0.9f);
				// Bancas mirando al paseo central.
				const float InnerX = SX > 0 ? G.Min.X : G.Max.X;
				Bench(InnerX - 120 * SX, 2600 * SY, SX > 0 ? 90.f : -90.f);
				const float InnerY = SY > 0 ? G.Min.Y : G.Max.Y;
				Bench(2000 * SX, InnerY - 120 * SY, SY > 0 ? 180.f : 0.f);
			}
		}
		// Pileta con la estatua dorada.
		Cyl(PavingCyl, FVector(0, 0, 0), 650.f, 60.f);
		Cyl(Water, FVector(0, 0, 0), 600.f, 64.f);
		Cyl(PavingCyl, FVector(0, 0, 60), 120.f, 300.f);
		Cyl(PavingCyl, FVector(0, 0, 340), 280.f, 40.f);
		Cyl(Gold, FVector(0, 0, 380), 38.f, 170.f);
		Sphere(Gold, FVector(0, 0, 575), FVector(30, 30, 34));
		Cyl(Gold, FVector(0, 0, 610), 6.f, 60.f, FRotator(30, 0, 0));
		// Faroles coloniales alrededor de la plaza.
		for (float Y = -4500; Y <= 4500; Y += 1500)
		{
			Lamp(3850, Y);
			Lamp(-3850, Y);
		}
		for (float X = -3000; X <= 3000; X += 1500)
		{
			Lamp(X, 4850);
			Lamp(X, -4850);
		}
	}

	void BuildCathedral()
	{
		// Atrio elevado con escalinata hacia la plaza.
		const float AtrioZ = 120.f;
		MinMax(ChurchStone, FVector(5700, -4600, -100), FVector(6600, 4600, AtrioZ));
		Stairs(FVector(5200, 0, 0), FVector(5700, 0, AtrioZ), 6000.f);
		// Cuerpo principal explorable (nave con pilares y altar).
		const FBox2D Nave = MakeRect(6600, -2400, 11400, 2400);
		Building(Nave, AtrioZ, 2200.f, ChurchStone, EFace::NX, BF_Hollow | BF_NoDecor, 0.f, 0.f, 500.f);
		// Retablo de la fachada alrededor de la puerta.
		MinMax(ChurchStone, FVector(6540, -1300, AtrioZ), FVector(6600, -250, 2700));
		MinMax(ChurchStone, FVector(6540, 250, AtrioZ), FVector(6600, 1300, 2700));
		MinMax(ChurchStone, FVector(6540, -250, AtrioZ + 300), FVector(6600, 250, 2700));
		Box(Dark, FVector(6535, 0, 1700), FVector(10, 260, 400));
		// Torres campanario.
		for (const float S : { 1.f, -1.f })
		{
			const FVector2D C(7100, 2900 * S);
			MinMax(ChurchStone, FVector(C.X - 500, C.Y - 500, -100), FVector(C.X + 500, C.Y + 500, 3200));
			for (const FVector2D Off : { FVector2D(-505, 0), FVector2D(505, 0), FVector2D(0, -505), FVector2D(0, 505) })
			{
				const bool bAlongX = Off.X == 0.f;
				Box(Dark, FVector(C + Off, 2800), bAlongX ? FVector(300, 12, 380) : FVector(12, 300, 380));
			}
			MinMax(ChurchStone, FVector(C.X - 560, C.Y - 560, 3200), FVector(C.X + 560, C.Y + 560, 3300));
			Cyl(ChurchCyl, FVector(C, 3300), 320.f, 320.f);
			Sphere(ChurchSphere, FVector(C, 3620), FVector(320, 320, 220));
			Cyl(ChurchCone, FVector(C, 3800), 60.f, 220.f);
		}
		// Capillas laterales: El Triunfo (sureste) y Jesús María (noroeste), con cúpulas.
		for (const float S : { 1.f, -1.f })
		{
			MinMax(ChurchStone, FVector(6600, 3400 * S, -100), FVector(9600, 4600 * S, 1500));
			Sphere(ChurchSphere, FVector(8100, 4000 * S, 1500), FVector(520, 520, 450));
			Cyl(ChurchCone, FVector(8100, 4000 * S, 1920), 50.f, 180.f);
		}
		// Interior: pilares, bancas y altar dorado.
		for (float X = 7600; X <= 10600; X += 1000)
		{
			for (const float Y : { -900.f, 900.f })
			{
				Cyl(ChurchCyl, FVector(X, Y, AtrioZ), 90.f, 2080.f);
			}
		}
		for (float X = 7300; X <= 10000; X += 380)
		{
			for (const float S : { 1.f, -1.f })
			{
				MinMax(Wood, FVector(X, 1150 * S, AtrioZ), FVector(X + 60, 2100 * S, AtrioZ + 85));
			}
		}
		MinMax(GoldCube, FVector(10900, -900, AtrioZ), FVector(11350, 900, AtrioZ + 900));
		MinMax(ChurchStone, FVector(10600, -700, AtrioZ), FVector(10800, 700, AtrioZ + 110));
		// Tejado de la nave.
		GableRoof(Nave, GetFace(Nave, EFace::NX), AtrioZ + 2200.f, ChurchStone);
	}

	void BuildCompania()
	{
		// Iglesia de la Compañía de Jesús: atrio, dos torres, retablo y cúpula.
		MinMax(ChurchStone, FVector(-1800, 6500, -100), FVector(1800, 7000, 60));
		Stairs(FVector(0, 6200, 0), FVector(0, 6500, 60), 2400.f);
		MinMax(ChurchStone, FVector(-1000, 7000, -100), FVector(1000, 11000, 1800));
		for (const float S : { 1.f, -1.f })
		{
			const FVector2D C(1400 * S, 7400);
			MinMax(ChurchStone, FVector(C.X - 400, C.Y - 400, -100), FVector(C.X + 400, C.Y + 400, 3000));
			for (const FVector2D Off : { FVector2D(-405, 0), FVector2D(405, 0), FVector2D(0, -405), FVector2D(0, 405) })
			{
				const bool bAlongX = Off.X == 0.f;
				Box(Dark, FVector(C + Off, 2650), bAlongX ? FVector(240, 12, 320) : FVector(12, 240, 320));
			}
			Cyl(ChurchCyl, FVector(C, 3000), 260.f, 260.f);
			Sphere(ChurchSphere, FVector(C, 3260), FVector(260, 260, 180));
			Cyl(ChurchCone, FVector(C, 3400), 50.f, 180.f);
			// Capillas laterales hasta Loreto y Av. El Sol.
			MinMax(ChurchStone, FVector(FMath::Min(1000 * S, 1800 * S), 7800, -100), FVector(FMath::Max(1000 * S, 1800 * S), 11000, 1000));
		}
		MinMax(ChurchStone, FVector(-1000, 6950, 60), FVector(1000, 7000, 2500));
		Box(Dark, FVector(0, 6945, 210), FVector(260, 10, 300));
		Box(Dark, FVector(0, 6945, 1500), FVector(220, 10, 360));
		Sphere(ChurchSphere, FVector(0, 9600, 1800), FVector(650, 650, 600));
		Cyl(ChurchCone, FVector(0, 9600, 2380), 70.f, 220.f);
		GableRoof(MakeRect(-1000, 7000, 1000, 11000), GetFace(MakeRect(-1000, 7000, 1000, 11000), EFace::NY), 1800.f, ChurchStone);
	}

	void BuildBlocks()
	{
		// --- Noreste: Hatun Rumiyoq / Triunfo, San Agustín, detrás de la Catedral ---
		const FBox2D A1 = MakeRect(4000, 6200, 9000, 14000);
		Frontage(A1, EFace::NY, 4000, 9000, 1000, 0, 250.f);                 // muro inca de Hatun Rumiyoq
		Frontage(A1, EFace::NX, 7200, 8500, 1000);                           // Av. El Sol
		Frontage(A1, EFace::NX, 11300, 14000, 1000);
		Frontage(A1, EFace::PX, 7200, 14000, 1000);                          // San Agustín
		const FBox2D A2 = MakeRect(10000, 6200, 14000, 14000);
		Frontage(A2, EFace::NY, 10000, 14000, 1000, 0, 250.f);
		Frontage(A2, EFace::NX, 7200, 14000, 1000);
		const FBox2D H = MakeRect(11400, -4600, 14000, 4600);
		Frontage(H, EFace::PY, 11400, 14000, 1000);
		Frontage(H, EFace::NY, 11400, 14000, 1000);
		MinMax(WallWhite, FVector(11400, -3600, -100), FVector(11600, 3600, 900)); // muro trasero

		// --- Sureste: detrás de la Compañía (Loreto - El Sol) ---
		const FBox2D B = MakeRect(-1800, 11000, 1800, 14000);
		Frontage(B, EFace::NX, 11000, 14000, 1000, 0, 400.f);                 // Loreto (muro inca)
		Frontage(B, EFace::PX, 11000, 14000, 1000);                           // Av. El Sol
		// Muros incas de Loreto: Amarucancha (lado Compañía) y Acllawasi (lado oeste).
		InkaWall(FVector2D(-1822, 7000), FVector2D(-1822, 11000), -40.f, 440.f, 44.f);

		// --- Sur: Mantas, Mercado, Acllawasi (Santa Catalina) ---
		const FBox2D C = MakeRect(-14000, 6200, -2600, 14000);
		Frontage(C, EFace::NY, -14000, -12500, 1000);
		Frontage(C, EFace::NY, -7500, -2600, 1000, 0, 0.f, 0.6f);
		Frontage(C, EFace::PX, 7200, 14000, 1000, 0, 400.f);

		// --- Suroeste: Portal de Comercio, Espaderos, Almacén ---
		const FBox2D D = MakeRect(-14000, -5000, -5200, 5000);
		Frontage(D, EFace::PX, -5000, -800, 1000, BF_Arcade);
		Frontage(D, EFace::PX, 800, 5000, 1000, BF_Arcade);
		Frontage(D, EFace::NY, -14000, -13000, 1000);
		Frontage(D, EFace::NY, -9000, -6200, 1000);
		Frontage(D, EFace::PY, -14000, -6200, 1000);

		// --- Oeste-noroeste: Plateros, Procuradores, Portal de Panes ---
		const FBox2D E = MakeRect(-14000, -11000, -5200, -6200);
		Frontage(E, EFace::PX, -11000, -6200, 1000);
		Frontage(E, EFace::PY, -14000, -6200, 1000);
		const FBox2D F1 = MakeRect(-4000, -11000, -500, -6200);
		Frontage(F1, EFace::PY, -4000, -500, 1000, BF_Arcade, 0.f, 0.7f);
		Frontage(F1, EFace::NX, -11000, -7200, 1000, 0, 0.f, 0.6f);
		Frontage(F1, EFace::PX, -11000, -7200, 1000, 0, 0.f, 0.6f);
		const FBox2D F2 = MakeRect(300, -11000, 4000, -6200);
		Frontage(F2, EFace::PY, 300, 4000, 1000, BF_Arcade, 0.f, 0.7f);
		Frontage(F2, EFace::NX, -11000, -7200, 1000, 0, 0.f, 0.6f);
		Frontage(F2, EFace::PX, -11000, -7200, 1000);                         // Suecia

		// --- Norte: Cuesta del Almirante y Suecia ---
		const FBox2D G = MakeRect(5200, -11000, 14000, -6200);
		Frontage(G, EFace::PY, 5200, 14000, 1000);
		Frontage(G, EFace::NX, -11000, -7200, 1000);
	}

	void BuildInteriors()
	{
		// Botica / Posta de Salud (Av. El Sol): mostrador y estantes.
		const FBox2D Botica = MakeRect(4000, 8500, 6600, 11300);
		Building(Botica, 0.f, 650.f, WallWhite, EFace::NX, BF_Hollow, 0.f, 9900.f);
		MinMax(Wood, FVector(5300, 9000, 0), FVector(5380, 10800, 100));
		MinMax(Wood, FVector(6400, 8700, 0), FVector(6560, 11100, 230));
		MinMax(Wood, FVector(4300, 8550, 0), FVector(6400, 8700, 200));
		Box(CarRed, FVector(3994, 9300, 520), FVector(10, 30, 110));
		Box(CarRed, FVector(3994, 9300, 520), FVector(10, 110, 30));

		// Mercado (al final de Mantas, camino a San Pedro): nave con puestos.
		const FBox2D Mercado = MakeRect(-12500, 6200, -7500, 10200);
		Building(Mercado, 0.f, 900.f, WallCream, EFace::NY, BF_Hollow, 0.f, -10000.f, 500.f);
		for (const float X : { -11500.f, -8500.f })
		{
			for (const float Y : { 7400.f, 8400.f, 9400.f })
			{
				MinMax(Wood, FVector(X - 120, Y - 55, 0), FVector(X + 120, Y + 55, 85));
				const EP Awning = (int32(X + Y) / 100) % 2 == 0 ? CarRed : CarYellow;
				Box(Awning, FVector(X, Y, 230), FVector(270, 140, 8));
				Cyl(MetalCyl, FVector(X - 125, Y + 60, 0), 4.f, 230.f);
				Cyl(MetalCyl, FVector(X + 125, Y + 60, 0), 4.f, 230.f);
			}
		}

		// Almacén abandonado (Espaderos): cajas, barriles y estanterías.
		const FBox2D Almacen = MakeRect(-13000, -5000, -9000, -600);
		Building(Almacen, 0.f, 800.f, WallOchre, EFace::NY, BF_Hollow, 0.f, -11000.f, 400.f);
		Crates(-12300, -3800, 3);
		Crates(-12200, -1500, 4);
		Crates(-9800, -1300, 3);
		Crates(-9700, -3700, 2);
		MinMax(Metal, FVector(-12950, -4600, 0), FVector(-12800, -1000, 260));

		// Tienda del Portal de Comercio: mostrador y estantes.
		const FBox2D Tienda = MakeRect(-6400, -800, -5200, 800);
		Building(Tienda, 0.f, 800.f, WallWhite, EFace::PX, BF_Hollow, 0.f, 0.f);
		MinMax(Wood, FVector(-5900, -650, 0), FVector(-5820, 300, 100));
		MinMax(Wood, FVector(-6370, -750, 0), FVector(-6250, 750, 220));
	}

	void BuildNorth()
	{
		// Mirador de San Cristóbal: terraza con muro de contención inca.
		MinMax(InkaStone, FVector(3000, -15000, -100), FVector(14000, -11000, MiradorZ - 10));
		MinMax(Paving, FVector(3000, -15000, MiradorZ - 10), FVector(14000, -11000, MiradorZ));
		InkaWall(FVector2D(3000, -10978), FVector2D(4000, -10978), -40.f, MiradorZ + 40.f, 44.f, 120.f, 260.f, 90.f, 150.f);
		Railing(FVector2D(3050, -11030), FVector2D(3950, -11030), MiradorZ);
		Railing(FVector2D(5250, -11030), FVector2D(13950, -11030), MiradorZ);
		// Iglesia de San Cristóbal y su torre.
		Building(MakeRect(8000, -14600, 10500, -12600), MiradorZ, 1000.f, WallWhite, EFace::PY, BF_NoDecor);
		Box(Dark, FVector(9250, -12595, MiradorZ + 150), FVector(200, 10, 300));
		MinMax(WallWhite, FVector(8000, -12600, MiradorZ), FVector(8700, -11900, MiradorZ + 1900));
		Box(Dark, FVector(8350, -11895, MiradorZ + 1600), FVector(220, 10, 300));
		Cyl(ChurchCone, FVector(8350, -12250, MiradorZ + 1900), 380.f, 420.f);
		for (const float X : { 6000.f, 7000.f, 11500.f, 12500.f })
		{
			Bench(X, -11400, 180.f);
		}
		Lamp(5500, -11500);
		Lamp(12000, -11500);
		Tree(13200, -14200, 1.3f, true);
		Tree(4000, -14300, 1.2f, true);

		// Ladera oeste (barrios en la falda del cerro) hasta la explanada de Sacsayhuamán.
		Ramp(Grass, FVector(-5500, -11000, 0), FVector(-5500, -18000, EsplanadaZ), 17000.f, 3000.f);
		for (int32 I = 0; I < 7; ++I)
		{
			const float X = -12500.f + I * 2000.f + Rng.FRandRange(-300.f, 300.f);
			const float Y = Rng.FRandRange(-16500.f, -12000.f);
			const float Base = GroundZ(X, Y + 350.f);
			const EP Wall = I % 3 == 0 ? WallOchre : WallCream;
			Building(MakeRect(X - 450, Y - 350, X + 450, Y + 350), Base, 550.f, Wall, EFace::PY, BF_NoDecor);
			Box(Dark, FVector(X, Y + 355, Base + 120), FVector(110, 10, 220));
			Tree(X + 900.f, Y + Rng.FRandRange(-400.f, 400.f), 1.2f, true);
		}
		// Subida del mirador a la explanada (prado).
		Ramp(Grass, FVector(8500, -15000, MiradorZ), FVector(8500, -18000, EsplanadaZ), 11000.f, 3000.f);
	}

	void BuildSacsayhuaman()
	{
		// Explanada.
		MinMax(Grass, FVector(-14000, -25000, -100), FVector(14000, -18000, EsplanadaZ));
		// Tres terrazas con muros en zigzag de grandes piedras.
		const float Lines[] = { -21000.f, -22200.f, -23400.f };
		const float Tops[] = { EsplanadaZ + 500.f, EsplanadaZ + 900.f, EsplanadaZ + 1300.f };
		for (int32 Tier = 0; Tier < 3; ++Tier)
		{
			const float Line = Lines[Tier];
			const float Top = Tops[Tier];
			const float TierBase = Tier == 0 ? EsplanadaZ : Tops[Tier - 1];
			MinMax(Grass, FVector(-9000, -25000, EsplanadaZ - 10), FVector(9000, Line, Top));
			// Relleno invisible bajo los dientes del zigzag (sin huecos donde quedarse atrapado).
			MinMax(Invisible, FVector(-9000, Line, EsplanadaZ), FVector(9000, Line + 700, Top - 2));
			for (float X = -9000; X < 9000; X += 1200)
			{
				const FVector2D P0(X, Line);
				const FVector2D P1(X + 600, Line + 700);
				const FVector2D P2(X + 1200, Line);
				InkaWall(P0, P1, TierBase - 20.f, Top - TierBase + 20.f, 260.f, 200.f, 420.f, 160.f, 260.f);
				InkaWall(P1, P2, TierBase - 20.f, Top - TierBase + 20.f, 260.f, 200.f, 420.f, 160.f, 260.f);
			}
			// Escalinata central por la puerta de cada terraza.
			const float RunLen = (Top - TierBase) * 1.8f;
			Stairs(FVector(0, Line + 700 + RunLen, TierBase), FVector(0, Line + 700, Top), 500.f);
		}
	}

	void BuildProps()
	{
		// Vehículos abandonados.
		Car(4600, 600, 90.f, CarRed);
		Car(-4600, 2500, -88.f, CarWhite);
		Car(0, -5600, 2.f, CarYellow);
		Car(-2500, 5600, 170.f, CarRust);
		Car(2800, -5650, 30.f, CarWhite, true);
		Car(2500, 8000, 95.f, CarYellow);
		Car(3300, 10500, 88.f, CarWhite, false, 1);
		Car(2150, 12300, 120.f, CarRed);
		Car(3500, 12900, 70.f, CarRust, true);
		Car(-9000, 5600, 0.f, CarWhite);
		Car(-10500, -5600, 180.f, CarRust);
		Car(-4600, -9000, 92.f, CarRed);
		Car(-12000, 5700, 15.f, CarYellow, false, 1);
		// Barricadas.
		Crates(5000, 5600, 3);
		Crates(-5000, -5700, 3);
		Crates(-2200, 9000, 2);
		Crates(9400, 12000, 2);
		// Faroles en las calles.
		for (float Y = 7000; Y <= 13500; Y += 2000)
		{
			Lamp(1950, Y);
			Lamp(3850, Y);
		}
		for (float X = 6500; X <= 13500; X += 2200)
		{
			Lamp(X, 4750);
			Lamp(X, -4750);
		}
		for (float X = -13000; X <= -6000; X += 2300)
		{
			Lamp(X, 5100);
			Lamp(X, -5100);
		}
		for (float Y = -10500; Y <= -7000; Y += 1800)
		{
			Lamp(-5100, Y);
			Lamp(-400, Y);
		}
		// Árboles en Av. El Sol.
		for (float Y = 8000; Y <= 13000; Y += 2500)
		{
			Tree(2950, Y, 0.8f);
		}
	}

	void BuildSigns()
	{
		SignPost(5400, 4750, 180.f, TEXT("Calle Triunfo"));
		WallSign(10000, 6175, GroundZ(10000, 5400) + 160.f, -90.f, TEXT("Piedra de los Doce Ángulos"));
		SignPost(11000, 5200, 180.f, TEXT("Hatun Rumiyoq"));
		SignPost(3800, 6400, -90.f, TEXT("Av. El Sol"));
		SignPost(-2450, 6400, -90.f, TEXT("Calle Loreto"));
		SignPost(-5400, 5100, 0.f, TEXT("Calle Mantas"));
		SignPost(-5400, -5100, 0.f, TEXT("Calle Espaderos"));
		SignPost(-4100, -6400, 90.f, TEXT("Calle Plateros"));
		SignPost(-550, -6400, 90.f, TEXT("Calle Procuradores"));
		SignPost(4100, -6400, 90.f, TEXT("Calle Suecia - Sacsayhuamán"));
		SignPost(5400, -4750, 180.f, TEXT("Cuesta del Almirante"));
		SignPost(5300, 3300, 180.f, TEXT("Catedral del Cusco"));
		SignPost(1600, 6350, -90.f, TEXT("Iglesia de la Compañía"));
		SignPost(-3600, -4600, 0.f, TEXT("Plaza de Armas"));
		SignPost(9400, 9600, 180.f, TEXT("Calle San Agustín"));
		WallSign(-10000, 6185, 620.f, -90.f, TEXT("Mercado"));
		WallSign(3985, 9900, 440.f, 180.f, TEXT("Botica - Posta de Salud"));
		WallSign(-11000, -5015, 560.f, -90.f, TEXT("Almacén"));
		WallSign(-5185, 0, 520.f, 0.f, TEXT("Tienda"));
		SignPost(4600, -11250, 90.f, TEXT("Mirador de San Cristóbal"));
		SignPost(1200, -18400, 90.f, TEXT("Sacsayhuamán"));
	}

	void BuildSurroundings()
	{
		// Cerros que rodean el valle (no accesibles, sin colisión).
		const struct { FVector C; FVector R; } Hills[] = {
			{ FVector(0, -52000, -6000), FVector(36000, 22000, 16000) },
			{ FVector(42000, -15000, -9000), FVector(26000, 30000, 18000) },
			{ FVector(-42000, -8000, -9000), FVector(26000, 34000, 17000) },
			{ FVector(5000, 46000, -12000), FVector(40000, 24000, 18000) },
			{ FVector(38000, 30000, -11000), FVector(24000, 24000, 17000) },
			{ FVector(-36000, 32000, -10000), FVector(24000, 24000, 15000) },
			{ FVector(-34000, -40000, -7000), FVector(22000, 22000, 16000) },
			{ FVector(34000, -42000, -7000), FVector(22000, 22000, 17000) },
		};
		for (const auto& Hill : Hills)
		{
			Sphere(Mountain, Hill.C, Hill.R);
		}
		// Límites invisibles del sector.
		MinMax(Invisible, FVector(-14200, -25000, -200), FVector(-14000, 14000, 6000));
		MinMax(Invisible, FVector(14000, -25000, -200), FVector(14200, 14000, 6000));
		MinMax(Invisible, FVector(-14000, 14000, -200), FVector(14000, 14200, 6000));
		MinMax(Invisible, FVector(-14000, -25200, -200), FVector(14000, -25000, 6000));
	}
};

AZSCCuscoBuilder::AZSCCuscoBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Root->SetMobility(EComponentMobility::Static);
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CityMaterial(TEXT("/Game/ZombieSurvivalCusco/Materials/M_ZSC_Ciudad.M_ZSC_Ciudad"));
	BaseMaterial = CityMaterial.Object;

	for (int32 Index = 0; Index < NumParts; ++Index)
	{
		const FPartSpec& Spec = PartSpecs[Index];
		UHierarchicalInstancedStaticMeshComponent* Part = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(
			FName(*FString::Printf(TEXT("Pieza_%s"), Spec.Name)));
		Part->SetupAttachment(Root);
		Part->SetMobility(EComponentMobility::Static);
		UStaticMesh* Mesh = nullptr;
		switch (Spec.Shape)
		{
		case EMeshShape::Cylinder: Mesh = CylinderMesh.Object; break;
		case EMeshShape::Sphere:   Mesh = SphereMesh.Object; break;
		case EMeshShape::Cone:     Mesh = ConeMesh.Object; break;
		default:                   Mesh = CubeMesh.Object; break;
		}
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionProfileName(Spec.bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Part->SetCastShadow(Spec.bShadow);
		Part->SetCanEverAffectNavigation(Spec.bCollision);
		if (Spec.CullDistance > 0.f)
		{
			Part->SetCullDistances(int32(Spec.CullDistance * 0.8f), int32(Spec.CullDistance));
		}
		if (Index == Invisible)
		{
			Part->SetHiddenInGame(true);
		}
		Parts.Add(Part);
	}
}

void AZSCCuscoBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

void AZSCCuscoBuilder::Rebuild()
{
	ApplyMaterials();
	Signs.Reset();
	FZSCCityGen Gen(*this, Seed);
	Gen.BuildAll();
	int32 Total = 0;
	for (int32 Index = 0; Index < Parts.Num() && Index < Gen.Inst.Num(); ++Index)
	{
		if (Parts[Index])
		{
			Parts[Index]->ClearInstances();
			Parts[Index]->AddInstances(Gen.Inst[Index], false, false);
			Total += Gen.Inst[Index].Num();
		}
	}
	UE_LOG(LogZSC, Log, TEXT("%s: sector del centro del Cusco generado (%d piezas, %d letreros)."), *GetNameSafe(this), Total, Signs.Num());
}

int32 AZSCCuscoBuilder::CountInstances() const
{
	int32 Total = 0;
	for (const UHierarchicalInstancedStaticMeshComponent* Part : Parts)
	{
		Total += Part ? Part->GetInstanceCount() : 0;
	}
	return Total;
}

void AZSCCuscoBuilder::BeginPlay()
{
	Super::BeginPlay();
	ApplyMaterials();
	if (CountInstances() == 0)
	{
		UE_LOG(LogZSC, Warning, TEXT("%s: el sector no estaba guardado en el mapa; se genera al empezar."), *GetNameSafe(this));
		Rebuild();
	}
	SpawnSigns();
	UE_LOG(LogZSC, Log, TEXT("%s: %d piezas, %d letreros."), *GetNameSafe(this), CountInstances(), Signs.Num());
}

void AZSCCuscoBuilder::ApplyMaterials()
{
	if (!BaseMaterial)
	{
		UE_LOG(LogZSC, Warning, TEXT("%s: falta el material M_ZSC_Ciudad."), *GetNameSafe(this));
		return;
	}
	for (int32 Index = 0; Index < Parts.Num() && Index < NumParts; ++Index)
	{
		if (!Parts[Index])
		{
			continue;
		}
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		MID->SetVectorParameterValue(TEXT("Color"), PartSpecs[Index].Color);
		MID->SetScalarParameterValue(TEXT("Rugosidad"), PartSpecs[Index].Roughness);
		Parts[Index]->SetMaterial(0, MID);
	}
}

void AZSCCuscoBuilder::SpawnSigns()
{
	for (const FZSCCitySign& Sign : Signs)
	{
		const FRotator Rot(0.f, Sign.Yaw, 0.f);
		const FVector Forward = Rot.Vector();
		for (int32 SideIndex = 0; SideIndex < (Sign.bDoubleSided ? 2 : 1); ++SideIndex)
		{
			const float Side = SideIndex == 0 ? 1.f : -1.f;
			UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
			Text->SetupAttachment(Root);
			Text->SetMobility(EComponentMobility::Movable);
			Text->SetRelativeLocationAndRotation(Sign.Location + Forward * (6.f * Side), FRotator(0.f, Sign.Yaw + (SideIndex == 0 ? 0.f : 180.f), 0.f));
			Text->SetHorizontalAlignment(EHTA_Center);
			Text->SetVerticalAlignment(EVRTA_TextCenter);
			Text->SetWorldSize(24.f);
			Text->SetTextRenderColor(FColor::White);
			Text->SetText(FText::FromString(Sign.Text));
			Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Text->RegisterComponent();
		}
	}
}

float AZSCCuscoBuilder::GroundZ(float X, float Y)
{
	// Calle Triunfo / Hatun Rumiyoq: sube hacia el noreste.
	if (X > 5200.f && Y >= 4600.f && Y <= 6200.f)
	{
		return TriunfoTop * FMath::Clamp((X - 5200.f) / 8800.f, 0.f, 1.f);
	}
	// San Agustín: baja desde Triunfo.
	if (X >= 9000.f && X <= 10000.f && Y > 6200.f && Y < 9500.f)
	{
		const float Top = TriunfoTop * (9500.f - 5200.f) / 8800.f;
		return Top * (1.f - (Y - 6200.f) / 3300.f);
	}
	// Cuesta del Almirante.
	if (X > 5200.f && Y >= -6200.f && Y <= -4600.f)
	{
		return CuestaTop * FMath::Clamp((X - 5200.f) / 8800.f, 0.f, 1.f);
	}
	// Calle Suecia (escaleras hacia el mirador).
	if (X >= 4000.f && X <= 5200.f && Y < -6200.f && Y >= -11000.f)
	{
		return MiradorZ * FMath::Clamp((-6200.f - Y) / 4800.f, 0.f, 1.f);
	}
	if (Y < -18000.f)
	{
		return EsplanadaZ;
	}
	if (Y < -11000.f)
	{
		if (X >= 3000.f)
		{
			// Mirador y subida a la explanada.
			return Y >= -15000.f ? MiradorZ : MiradorZ + (EsplanadaZ - MiradorZ) * FMath::Clamp((-15000.f - Y) / 3000.f, 0.f, 1.f);
		}
		// Ladera oeste.
		return EsplanadaZ * FMath::Clamp((-11000.f - Y) / 7000.f, 0.f, 1.f);
	}
	return 0.f;
}
