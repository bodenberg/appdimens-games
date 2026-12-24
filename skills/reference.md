# API Quick Reference — AppDimens Games 3.2.0 (family parity)

## Kotlin code (px out)
Int/Float: sdp sdpa sdpi sdpia · hdp hdpa hdpi hdpia · wdp wdpa wdpi wdpia
Text: ssp sspa sspi sspia · hsp wsp · sem hem wem (fixed)
Inverters: sdpPh sdpLh sdpPw sdpLw · hdpLw hdpPw · wdpLh wdpPh (all with ignoreMultiWindows flag)
Hatches: Number.toDynamicScaledDp/Px(context, qualifier, inverter, ignoreMultiWindows, applyAspectRatio, customSensitivityK)
Facilitators: sdpRotate(ctx, rotationValue, targetOrientation[, qualifier]) · sdpMode(ctx, modeValue, uiModeType) ·
  sdpQualifier(ctx, qualifiedValue, qualifierType, threshold) · sdpScreen(ctx, screenValue, uiModeType, qualifierType, threshold)
Builder: Number.scaledDp() → .aspectRatio(k?) .ignoreMultiWindows() .screen(mode,value|.mode,q,t,value) .qualifier(q,t,value) .orientation(o,value) → .sdp(ctx)|.dp(ctx)
Java: DimenSdp.{sdp,sdpa,sdpi,sdpia,hdp,hdpi,wdp,wdpi}(ctx,v) · getDimensionInPx/Dp(...) · scaled(v) · warmupCache()

## Compose (@get:Composable)
Number.sdp/.sdpa/.sdpi/.sdpia : Dp · Number.sdpPx/.sdpaPx/.sdpiPx : Float
hdp/hdpa/hdpi, hdpPx · wdp/wdpa/wdpi, wdpPx
Text: Number.ssp/.sspi : TextUnit · Number.semPx : Float (fixed px)
Provider: AppDimensProvider { } · locals LocalDimenMetrics, LocalUiModeType · currentDimenMetrics()

## World layer
Vec2/Vec3 · RectF · ViewportMode{FIT_ALL,FIT_WIDTH,FIT_HEIGHT,STRETCH,CROP} → ViewportTransform
WorldScale.fitPx/fillPx(metrics,designW,designH) = min/max(winW/designW, winH/designH)·density (≡ FIT_ALL/CROP) · WorldScale.toScreen(v,…)

## Satellites prefixes (code + compose, suffixes a/i/ia)
psdp phdp pwdp + spaceW/Sw/H(i) · pwsdp · fsdp · asdp · dgsdp · flsdp · ftsdp · isdp · logsdp · prsdp · dsdp
Text (× font scale; code px, Compose sp): pssp pwssp fssp assp dgssp flssp ftssp issp logssp prssp dssp

## Native C++
using namespace appdimens::games;
Metrics::make(wDp,hDp,swDp,dpiDpi,fontScale=1,fullscreen=true) → updateMetrics(m)
Reads: metrics() | invariantMetrics()
math:: scaledDp scaledArDp widthDp heightDp calculateScaledDp percentOfAxisDp powerDp fluidDp autoDp
       logarithmicDp interpolatedDp diagonalDp perimeterDp fitDp fillDp densityDp toPx scaleVecFit
render:: viewportRect glRect vkViewport dxViewport ortho (column-major float[16])
C99: adg_make adg_scaled adg_scaled_a adg_hdp adg_wdp adg_power adg_fluid adg_auto adg_logarithmic
     adg_interpolated adg_diagonal adg_perimeter adg_fit adg_fill adg_density adg_to_px
Kotlin JNI: com.appdimens.games.jni.NativeBridge.updateMetrics/scaled/scaledAr/scaledInvariant/power/fluid/auto/logarithmic/diagonal/fit/fill/toPx

## C#
AppDimensGames.Screen.Update(wDp,hDp,dpi) · MathKernels.Scaled/ScaledAr/ScaledInvariant/Width/Height/
PercentOfWidth/Power/Fluid/Auto/Logarithmic/Interpolated/Diagonal/Fit/Fill/ToPx · Custom: CustomKernels.Cdp/CdpInvariant/CdpPx/Csp/CspPx/Factor/Explain (strategy or formula string), CustomGames.Formula("base * …"), CustomScaleStrategy.Create(s => s.Clamp(s.Width / 360f, 0.85f, 1.8f)), ScalingStrategy.Formula(s => s.Base * …), ScalingStrategy.Define, ScalingStrategies.LoadJson, CustomGames.DeviceClassResolver (docs: DOCUMENTATION/strategies/custom/, agent notes: custom.md) · World.ViewportRect(mode,w,h,dw,dh) · Units.Mm/Cm/InchToPx
