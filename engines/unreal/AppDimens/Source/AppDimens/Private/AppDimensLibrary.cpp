#include "AppDimensLibrary.h"
#include "AppDimensSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "appdimens/graphics.h"

static const ad_metrics* Live()
{
	static ad_metrics Fallback;
	static bool bInit = false;
	if (UAppDimensSubsystem* S = UAppDimensSubsystem::Get()) return &S->Metrics();
	if (!bInit) { ad_metrics_make(&Fallback, 300, 533, 1, 1); bInit = true; }
	return &Fallback;
}

float UAppDimensLibrary::Sdp(float V) { return adg_ref_px(Live(), AD_SCALED, V); }
float UAppDimensLibrary::Hdp(float V) { return ad_dp(Live(), AD_SCALED, AD_SLOT(AD_VAR_H, 0), V); }
float UAppDimensLibrary::Wdp(float V) { return ad_dp(Live(), AD_SCALED, AD_SLOT(AD_VAR_W, 0), V); }
float UAppDimensLibrary::ASdp(float V) { return adg_ref_px(Live(), AD_AUTO, V); }
float UAppDimensLibrary::Ssp(float V) { return adg_ref_text_px(Live(), AD_SCALED, V); }
float UAppDimensLibrary::ASsp(float V) { return adg_ref_text_px(Live(), AD_AUTO, V); }
float UAppDimensLibrary::LOGSsp(float V) { return adg_ref_text_px(Live(), AD_LOGARITHMIC, V); }
float UAppDimensLibrary::FTSdp(float V) { return adg_ref_px(Live(), AD_FIT, V); }
float UAppDimensLibrary::FLSdp(float V) { return adg_ref_px(Live(), AD_FILL, V); }
float UAppDimensLibrary::LOGSdp(float V) { return adg_ref_px(Live(), AD_LOGARITHMIC, V); }

float UAppDimensLibrary::ResolveToken(const FString& Token, float Value)
{
	UAppDimensSubsystem* S = UAppDimensSubsystem::Get();
	return S ? S->Resolve(Token, Value) : Value;
}

float UAppDimensLibrary::HorizontalFovForAspect(EAppDimensFovPolicy Policy, float DesignHFovDeg, float DesignAspect, float Aspect, float MaxHFovDeg)
{
	if (DesignAspect <= 0.f || Aspect <= 0.f) return DesignHFovDeg;
	const float DesignV = adg_vfov_from_hfov(DesignHFovDeg * ADG_DEG2RAD, DesignAspect);
	const float V = adg_fov_for_aspect((adg_fov_policy)Policy, DesignV, DesignAspect, Aspect, MaxHFovDeg * ADG_DEG2RAD);
	return adg_hfov_from_vfov(V, Aspect) * ADG_RAD2DEG;
}

FIntPoint UAppDimensLibrary::RenderResolution(EAppDimensUpscaler U, EAppDimensQuality Q, FIntPoint Display)
{
	const adg_render_size R = adg_upscale_render_size((adg_upscaler)U, (adg_upscale_quality)Q, (uint32_t)FMath::Max(Display.X, 1), (uint32_t)FMath::Max(Display.Y, 1));
	return FIntPoint((int32)R.width, (int32)R.height);
}

float UAppDimensLibrary::ScreenPercentage(EAppDimensUpscaler U, EAppDimensQuality Q)
{
	return 100.f / adg_upscale_ratio((adg_upscaler)U, (adg_upscale_quality)Q);
}

void UAppDimensLibrary::ApplyUpscalerPreset(EAppDimensUpscaler U, EAppDimensQuality Q)
{
	if (IConsoleVariable* SP = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
	{
		SP->Set(ScreenPercentage(U, Q), ECVF_SetByGameSetting);
	}
	if (U == EAppDimensUpscaler::TSR)
	{
		if (IConsoleVariable* AA = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod")))
		{
			AA->Set(4, ECVF_SetByGameSetting);
		}
	}
}

float UAppDimensLibrary::MipBias(EAppDimensUpscaler U, int32 RenderWidth, int32 DisplayWidth)
{
	return adg_upscale_mip_bias((adg_upscaler)U, (uint32_t)FMath::Max(RenderWidth, 0), (uint32_t)FMath::Max(DisplayWidth, 0));
}

static adg_device Device()
{
	adg_device D;
	D.vendor = adg_gpu_vendor_from_id(GRHIVendorId);
	if (D.vendor == ADG_GPU_UNKNOWN) D.vendor = adg_gpu_vendor_from_name(TCHAR_TO_ANSI(*GRHIAdapterName));
	const FString Rhi(GDynamicRHI ? GDynamicRHI->GetName() : TEXT("")); // "D3D12", "Vulkan", "Metal"…
	const auto Is = [&Rhi](const char* Name) { return adg__contains(TCHAR_TO_ANSI(*Rhi), Name) != 0; };
	D.api = Is("d3d11") ? ADG_GFX_D3D11 : Is("d3d12") ? ADG_GFX_D3D12 : Is("metal") ? ADG_GFX_METAL
		: !Is("opengl") ? ADG_GFX_VULKAN : PLATFORM_ANDROID ? ADG_GFX_OPENGL_ES : ADG_GFX_OPENGL;
	D.upscalers = D.framegens = 0;
	D.motion_vectors = 1; // Unreal renders velocity and depth on every path that has temporal upscaling
	D.low_power = PLATFORM_ANDROID || PLATFORM_IOS;
	return D;
}

EAppDimensUpscaler UAppDimensLibrary::PickUpscaler(const TArray<EAppDimensUpscaler>& Available)
{
	adg_device D = Device();
	for (const EAppDimensUpscaler U : Available) D.upscalers |= ADG_BIT(U);
	return (EAppDimensUpscaler)adg_pick_upscaler(&D);
}

EAppDimensFrameGenerator UAppDimensLibrary::PickFrameGenerator(const TArray<EAppDimensFrameGenerator>& Available)
{
	adg_device D = Device();
	for (const EAppDimensFrameGenerator G : Available) D.framegens |= ADG_BIT(G);
	return (EAppDimensFrameGenerator)adg_pick_framegen(&D);
}

FAppDimensFramePlan UAppDimensLibrary::PlanFrameGeneration(float SustainedFps, float RefreshHz, int32 MaxMultiplier, float MinRenderFps, bool bVariableRefresh)
{
	const adg_framegen_plan P = adg_plan_framegen(SustainedFps, RefreshHz, MaxMultiplier, MinRenderFps, bVariableRefresh ? 1 : 0);
	FAppDimensFramePlan Out;
	Out.Multiplier = P.multiplier; Out.RenderFps = P.render_fps; Out.DisplayFps = P.display_fps; Out.AddedLatencyMs = P.added_latency_ms;
	return Out;
}

float UAppDimensLibrary::PacedFps(float RefreshHz, float AchievableFps, float MinFps) { return adg_paced_fps(RefreshHz, AchievableFps, MinFps); }

void UAppDimensLibrary::ApplyFramePlan(const FAppDimensFramePlan& Plan)
{
	if (IConsoleVariable* Max = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		Max->Set(Plan.RenderFps, ECVF_SetByGameSetting);
	}
}

float UAppDimensLibrary::LodDistance(float Size, float TargetPx, float HFovDeg, FIntPoint Viewport)
{
	if (Viewport.Y <= 0 || Viewport.X <= 0) return 0.f;
	const float Aspect = (float)Viewport.X / (float)Viewport.Y;
	const float V = adg_vfov_from_hfov(HFovDeg * ADG_DEG2RAD, Aspect);
	return adg_lod_distance(Size, TargetPx, V, (float)Viewport.Y);
}
