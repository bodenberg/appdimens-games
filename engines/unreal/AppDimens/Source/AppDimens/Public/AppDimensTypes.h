#pragma once

#include "CoreMinimal.h"
#include "AppDimensTypes.generated.h"

/** Scaling strategies (same order as the AppDimens core). */
UENUM(BlueprintType)
enum class EAppDimensStrategy : uint8
{
	Scaled, Auto, Percent, Power, Fluid, Interpolated, Logarithmic, Diagonal, Perimeter, Fit, Fill, Density
};

UENUM(BlueprintType)
enum class EAppDimensUpscaler : uint8
{
	None, FSR1, FSR2, FSR3, DLSS, XeSS, MetalFX, TSR, PSSR, SGSR, SGSR2, ArmASR, ArmNSS, AdrenoNeuralFusion
};

/** Frame generators (same order as adg_framegen). BuiltIn is the AppDimens shader, for engines that call it themselves. */
UENUM(BlueprintType)
enum class EAppDimensFrameGenerator : uint8
{
	None, FSR, DLSS, XeSS, MetalFX, AdrenoNeuralFusion, ArmNFRU, BuiltIn
};

/** How to run frame generation: cap the game at RenderFps, show Multiplier frames per rendered one. */
USTRUCT(BlueprintType)
struct FAppDimensFramePlan
{
	GENERATED_BODY()

	/** 1 = frame generation off. */
	UPROPERTY(BlueprintReadOnly, Category = "AppDimens") int32 Multiplier = 1;
	UPROPERTY(BlueprintReadOnly, Category = "AppDimens") float RenderFps = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "AppDimens") float DisplayFps = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "AppDimens") float AddedLatencyMs = 0.f;
};

UENUM(BlueprintType)
enum class EAppDimensQuality : uint8
{
	NativeAA, UltraQualityPlus, UltraQuality, Quality, Balanced, Performance, UltraPerformance
};

UENUM(BlueprintType)
enum class EAppDimensFovPolicy : uint8
{
	HorPlus, VertMinus, Hybrid
};
