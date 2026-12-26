#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "AppDimensTypes.h"
#include "AppDimensLibrary.generated.h"

UCLASS()
class APPDIMENS_API UAppDimensLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	// Family tokens, named like AppDimens.Net (Sdp, ASdp, FTSdp…): px at the reference → px now.
	// Any other token: ResolveToken("hdpLwa", v).
	/** Scaled. */
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float Sdp(float ReferencePx);
	/** Scaled on the height / width axis. */
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float Hdp(float ReferencePx);
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float Wdp(float ReferencePx);
	/** Auto: calm growth on 4K / ultrawide / TVs. */
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float ASdp(float ReferencePx);
	/** Text (× accessibility text scale): scaled, auto, logarithmic. */
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float Ssp(float ReferencePx);
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float ASsp(float ReferencePx);
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float LOGSsp(float ReferencePx);
	/** Fit: never overflows on unusual aspects. Fill: always covers. Logarithmic: TVs / very large screens. */
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float FTSdp(float ReferencePx);
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float FLSdp(float ReferencePx);
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float LOGSdp(float ReferencePx);
	UFUNCTION(BlueprintPure, Category = "AppDimens") static float ResolveToken(const FString& Token, float Value);

	/** Horizontal FOV (degrees, UE camera convention) for the current/any aspect from the FOV designed at DesignAspect. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Camera")
	static float HorizontalFovForAspect(EAppDimensFovPolicy Policy, float DesignHorizontalFovDeg, float DesignAspect, float Aspect, float MaxHorizontalFovDeg = 0.f);

	/** Render resolution for an upscaler preset at a display size. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Upscaling")
	static FIntPoint RenderResolution(EAppDimensUpscaler Upscaler, EAppDimensQuality Quality, FIntPoint Display);

	/** Screen percentage (100 / ratio) for a preset — e.g. DLSS Quality = 66.67. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Upscaling")
	static float ScreenPercentage(EAppDimensUpscaler Upscaler, EAppDimensQuality Quality);

	/** Sets r.ScreenPercentage (and r.AntiAliasingMethod=4 for TSR). Vendor plugins (DLSS/FSR/XeSS) read the screen percentage or their own quality cvar. */
	UFUNCTION(BlueprintCallable, Category = "AppDimens|Upscaling")
	static void ApplyUpscalerPreset(EAppDimensUpscaler Upscaler, EAppDimensQuality Quality);

	UFUNCTION(BlueprintPure, Category = "AppDimens|Upscaling")
	static float MipBias(EAppDimensUpscaler Upscaler, int32 RenderWidth, int32 DisplayWidth);

	/** Best upscaler for this GPU among the plugins your project enables and that report support on this machine. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Upscaling")
	static EAppDimensUpscaler PickUpscaler(const TArray<EAppDimensUpscaler>& Available);

	/** Best frame generator for this GPU, under the same rule. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Frame Generation")
	static EAppDimensFrameGenerator PickFrameGenerator(const TArray<EAppDimensFrameGenerator>& Available);

	/** Whether frame generation helps, how many frames, and the even rate to render at. SustainedFps is measured with the
	 *  generator on. MinRenderFps 0 means 40. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Frame Generation")
	static FAppDimensFramePlan PlanFrameGeneration(float SustainedFps, float RefreshHz, int32 MaxMultiplier, float MinRenderFps = 0.f, bool bVariableRefresh = false);

	/** Highest rate up to AchievableFps that divides the refresh rate evenly, so that every frame lasts the same. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|Frame Generation")
	static float PacedFps(float RefreshHz, float AchievableFps, float MinFps = 30.f);

	/** Sets t.MaxFPS to the rate of the plan. Turn the generator itself on in the vendor's plugin. */
	UFUNCTION(BlueprintCallable, Category = "AppDimens|Frame Generation")
	static void ApplyFramePlan(const FAppDimensFramePlan& Plan);

	/** Distance at which an object of Size (cm) covers TargetPx — resolution/FOV independent LOD thresholds. */
	UFUNCTION(BlueprintPure, Category = "AppDimens|LOD")
	static float LodDistance(float Size, float TargetPx, float HorizontalFovDeg, FIntPoint Viewport);
};
