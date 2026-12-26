#include "AppDimensDemoHUD.h"
#include "AppDimensLibrary.h"
#include "AppDimensSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"

namespace
{
const FLinearColor Background(0.004f, 0.005f, 0.008f), Card(0.009f, 0.012f, 0.02f), Accent(0.f, 0.78f, 1.f), Warm(1.f, 0.55f, 0.f), Muted(0.32f, 0.37f, 0.46f);
const TCHAR* const Pages[] = {TEXT("Strategies"), TEXT("Custom"), TEXT("Resize"), TEXT("Units"), TEXT("Text"), TEXT("Window"), TEXT("Upscaling")};
const TCHAR* const Names[] = {TEXT("Scaled"), TEXT("Auto"), TEXT("Percent"), TEXT("Power"), TEXT("Fluid"), TEXT("Interpolated"),
	TEXT("Logarithmic"), TEXT("Diagonal"), TEXT("Perimeter"), TEXT("Fit"), TEXT("Fill"), TEXT("Density")};
const TCHAR* const Tokens[] = {TEXT("sdp"), TEXT("asdp"), TEXT("psdp"), TEXT("pwsdp"), TEXT("fsdp"), TEXT("isdp"),
	TEXT("logsdp"), TEXT("dgsdp"), TEXT("prsdp"), TEXT("ftsdp"), TEXT("flsdp"), TEXT("dsdp")};
constexpr const char* Formula = "base * pow(sw / 360, 0.8)";

double ArcadeFactor(const adc_screen* Screen, void*)
{
	return FMath::Clamp(Screen->smallest_width / 360.0, 0.85, 1.6) * (Screen->landscape ? 0.9 : 1.0);
}
} // namespace

void AAppDimensDemoHUD::BeginPlay()
{
	Super::BeginPlay();
	Arcade = adc_custom_factor("arcadeHud", ArcadeFactor, nullptr);
	FString Json;
	char Error[256] = "no such file";
	if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectContentDir() / TEXT("Strategies/strategies.json"))) || !adc_load_json(TCHAR_TO_UTF8(*Json), Error, sizeof(Error)))
	{
		UE_LOG(LogTemp, Error, TEXT("strategies.json: %s"), UTF8_TO_TCHAR(Error));
	}
	ApplyQuality(Quality);
}

void AAppDimensDemoHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	adc_free(Arcade);
	Arcade = nullptr;
	adc_reset();
	Super::EndPlay(Reason);
}

const ad_metrics& AAppDimensDemoHUD::Metrics() const { return UAppDimensSubsystem::Get()->Metrics(); }
float AAppDimensDemoHUD::Px(float DesignPx, EAppDimensStrategy Strategy) const { return UAppDimensSubsystem::Get()->Px(Strategy, DesignPx); }
float AAppDimensDemoHUD::TextPx(float DesignPx) const { return UAppDimensLibrary::ASsp(DesignPx); }

FVector2D AAppDimensDemoHUD::TextSize(const FString& String, float SizePx) const
{
	UFont* Font = GEngine->GetLargeFont();
	float W = 0.f, H = 0.f;
	GetTextSize(String, W, H, Font, SizePx / Font->GetMaxCharHeight());
	return FVector2D(W, H);
}

FVector2D AAppDimensDemoHUD::Text(const FString& String, float AtX, float AtY, float SizePx, const FLinearColor& Color)
{
	UFont* Font = GEngine->GetLargeFont();
	DrawText(String, Color, AtX, AtY, Font, SizePx / Font->GetMaxCharHeight());
	return TextSize(String, SizePx);
}

void AAppDimensDemoHUD::Line(const FString& String, const FLinearColor& Color, float DesignPx)
{
	Text(String, Margin, Y, TextPx(DesignPx), Color);
	Y += TextPx(DesignPx) * 1.3f;
}

void AAppDimensDemoHUD::Bar(const FString& Name, const FString& Code, float SizePx)
{
	Line(FString::Printf(TEXT("%s    %s = %.1f px"), *Name, *Code, SizePx), Muted, 18.f);
	DrawRect(Accent, Margin, Y, SizePx, Px(8.f));
	Y += Px(14.f);
}

void AAppDimensDemoHUD::Button(const FString& Label, bool bSelected)
{
	const float Pad = Px(12.f), Size = TextPx(20.f);
	const FVector2D Room = TextSize(Label, Size);
	const float W = static_cast<float>(Room.X) + 2.f * Pad, H = FMath::Max(Size + 2.f * Pad, Px(44.f));
	if (X + W > Canvas->SizeX - Margin && X > Margin)
	{
		X = Margin;
		Y += H + Px(6.f);
	}
	DrawRect(bSelected ? Accent : Card, X, Y, W, H);
	Text(Label, X + Pad, Y + (H - Size) / 2.f, Size, bSelected ? FLinearColor::Black : FLinearColor::White);
	AddHitBox(FVector2D(X, Y), FVector2D(W, H), FName(*Label), true);
	X += W + Px(6.f);
}

void AAppDimensDemoHUD::NextRow()
{
	X = Margin;
	Y += Px(44.f) + TextPx(20.f);
}

void AAppDimensDemoHUD::Outline(float AtX, float AtY, float W, float H, const FLinearColor& Color)
{
	const float T = FMath::Max(1.f, Px(2.f));
	DrawRect(Color, AtX, AtY, W, T);
	DrawRect(Color, AtX, AtY + H - T, W, T);
	DrawRect(Color, AtX, AtY, T, H);
	DrawRect(Color, AtX + W - T, AtY, T, H);
}

void AAppDimensDemoHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !UAppDimensSubsystem::Get()) return;
	if (Page != TEXT("Upscaling")) DrawRect(Background, 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);
	Margin = Px(16.f);
	X = Y = Margin;
	for (const TCHAR* Name : Pages) Button(Name, Page == Name);
	NextRow();
	if (Page == TEXT("Strategies")) Strategies();
	else if (Page == TEXT("Custom")) Custom();
	else if (Page == TEXT("Resize")) Resize();
	else if (Page == TEXT("Units")) Units();
	else if (Page == TEXT("Text")) Texts();
	else if (Page == TEXT("Window")) Window();
	else Upscaling();
	// The setting that changes every text above.
	X = Margin;
	Y = Canvas->SizeY - Margin - Px(44.f);
	Button(TEXT("text -"), false);
	Button(TEXT("text +"), false);
}

void AAppDimensDemoHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);
	const FString Name = BoxName.ToString();
	for (const TCHAR* P : Pages) if (Name == P) Page = Name;
	if (Name == TEXT("text -") || Name == TEXT("text +"))
	{
		TextScale = FMath::Clamp(TextScale + (Name == TEXT("text +") ? 0.1f : -0.1f), 0.8f, 2.f);
		UAppDimensSubsystem::Get()->SetTextScale(TextScale);
	}
	if (Name == TEXT("native")) ApplyQuality(EAppDimensQuality::NativeAA);
	if (Name == TEXT("quality")) ApplyQuality(EAppDimensQuality::Quality);
	if (Name == TEXT("balanced")) ApplyQuality(EAppDimensQuality::Balanced);
	if (Name == TEXT("performance")) ApplyQuality(EAppDimensQuality::Performance);
	if (Name == TEXT("governor"))
	{
		bGovernor = !bGovernor;
		ApplyQuality(Quality);
	}
}

void AAppDimensDemoHUD::Strategies()
{
	Line(TEXT("The same 100 units in every strategy"), Warm, 26.f);
	for (int32 I = 0; I < AD_STRATEGY_COUNT; I++) Bar(Names[I], FString::Printf(TEXT("100 %s"), Tokens[I]), Px(100.f, static_cast<EAppDimensStrategy>(I)));
	// Any token of the family also works as text, e.g. from a data table: width, aspect ratio, split screen, text...
	for (const TCHAR* Token : {TEXT("sdpa"), TEXT("sdpi"), TEXT("hdp"), TEXT("wdp")})
	{
		Bar(Token, FString::Printf(TEXT("ResolveToken(\"%s\", 100)"), Token), UAppDimensLibrary::ResolveToken(Token, 100.f));
	}
}

void AAppDimensDemoHUD::Custom()
{
	char Message[256] = "";
	Line(TEXT("In code"), Warm, 26.f);
	Bar(TEXT("arcadeHud"), TEXT("adc_custom_factor(...)"), adc_dp(Arcade, &Metrics(), 100.f));
	Line(TEXT("In a formula"), Warm, 26.f);
	if (const adc_strategy* S = adc_formula(Formula, Message, sizeof(Message))) Bar(UTF8_TO_TCHAR(Formula), TEXT("adc_formula(...)"), adc_dp(S, &Metrics(), 100.f));
	Line(TEXT("In JSON: edit Content/Strategies/strategies.json"), Warm, 26.f);
	const auto Show = [this](const char* Id)
	{
		if (const adc_strategy* S = adc_get(Id)) Bar(UTF8_TO_TCHAR(Id), TEXT("adc_get(id)"), adc_dp(S, &Metrics(), 100.f));
	};
	for (const char* Id : {"brand", "brandText", "hud"}) Show(Id);
	Line(TEXT("Presets"), Warm, 26.f);
	for (const char* Id : {"tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText"}) Show(Id);
}

void AAppDimensDemoHUD::Resize()
{
	Line(TEXT("Largest size that fits"), Warm, 26.f);
	Line(TEXT("The box changes; the text and the grid take the largest step that fits."), Muted, 18.f);
	struct FRoom { AAppDimensDemoHUD* Hud; float W, H; } Room{this, (Canvas->SizeX - 2.f * Margin) * (0.6f + 0.35f * FMath::Sin(static_cast<float>(GetWorld()->GetTimeSeconds()))), Px(150.f)};
	Outline(Margin, Y, Room.W, Room.H, Muted);
	const double Size = ad_resize_fit(8, 400, 1, [](ad_real V, void* User)
	{
		const FRoom* R = static_cast<const FRoom*>(User);
		const FVector2D T = R->Hud->TextSize(TEXT("GAME OVER"), static_cast<float>(V));
		return static_cast<int>(T.X <= R->W && T.Y <= R->H);
	}, &Room);
	Text(TEXT("GAME OVER"), Margin, Y, static_cast<float>(Size), Warm);
	Y += Room.H + Px(8.f);
	Line(FString::Printf(TEXT("ad_resize_fit -> text of %.0f px"), Size), Muted, 18.f);
	FRoom Slot{this, Room.W / 6.f - Px(6.f), Px(110.f)};
	const float Side = static_cast<float>(ad_resize_fit(8, 200, 2, [](ad_real V, void* User)
	{
		const FRoom* R = static_cast<const FRoom*>(User);
		return static_cast<int>(V <= R->W && V <= R->H);
	}, &Slot));
	for (int32 I = 0; I < 6; I++) Outline(Margin + I * (Side + Px(6.f)), Y, Side, Side, Muted);
	Y += Side + Px(8.f);
	Line(FString::Printf(TEXT("inventory of 6: %.0f px each"), Side), Muted, 18.f);
}

void AAppDimensDemoHUD::Units()
{
	const ad_metrics& M = Metrics();
	Line(TEXT("Physical sizes"), Warm, 26.f);
	Line(FString::Printf(TEXT("From the %.0f dpi that the screen reports. Hold a ruler to it."), static_cast<double>(M.in.dpi)), Muted, 18.f);
	Bar(TEXT("10 mm"), TEXT("ad_mm_px(10)"), static_cast<float>(ad_mm_px(&M, 10)));
	Bar(TEXT("5 cm"), TEXT("ad_cm_px(5)"), static_cast<float>(ad_cm_px(&M, 5)));
	Bar(TEXT("1 inch"), TEXT("ad_inch_px(1)"), static_cast<float>(ad_inch_px(&M, 1)));
	Bar(TEXT("Smallest touch target (9 mm)"), TEXT("adg_min_touch_px"), adg_min_touch_px(&M));
	Bar(TEXT("Smallest text for a TV"), TEXT("adg_min_text_px(TV)"), adg_min_text_px(ADG_DEVICE_TV, Canvas->SizeY, &M));
}

void AAppDimensDemoHUD::Texts()
{
	const ad_metrics& M = Metrics();
	Line(FString::Printf(TEXT("Text, at a font scale of %.1f (buttons below)"), TextScale), Warm, 26.f);
	const auto Sample = [this](const TCHAR* String, float Size) { Text(String, Margin, Y, Size, FLinearColor::White); Y += Size * 1.4f; };
	Sample(TEXT("Ssp(30) follows the screen and the setting"), UAppDimensLibrary::Ssp(30.f));
	Sample(TEXT("Sdp(30) ignores the setting"), UAppDimensLibrary::Sdp(30.f));
	Sample(TEXT("ASsp(30) grows more slowly on big screens"), UAppDimensLibrary::ASsp(30.f));
	if (const adc_strategy* S = adc_get("readableText")) Sample(TEXT("readableText stops at 1.3x"), adc_sp(S, &M, 30.f));
	if (const adc_strategy* S = adc_get("gameHud")) Sample(TEXT("gameHud ignores the setting"), adc_sp(S, &M, 30.f));
}

void AAppDimensDemoHUD::Window()
{
	const ad_metrics& M = Metrics();
	const float W = Canvas->SizeX, H = Canvas->SizeY;
	Line(TEXT("This window"), Warm, 26.f);
	Line(FString::Printf(TEXT("%.0f x %.0f px, %s, %.1f x %.1f units"), W, H, M.is_landscape ? TEXT("landscape") : TEXT("portrait"), static_cast<double>(M.in.width), static_cast<double>(M.in.height)), FLinearColor::White);
	Bar(TEXT("60, or 120 in landscape"), TEXT("ad_pick_orientation(60, 120)"), Px(static_cast<float>(ad_pick_orientation(&M, 60, 120))));
	Line(TEXT("A 1920 x 1080 world in this window: the window is blue, the world yellow"), Warm, 22.f);
	const TCHAR* const Modes[] = {TEXT("fit"), TEXT("fill"), TEXT("stretch"), TEXT("fit width"), TEXT("fit height"), TEXT("expand"), TEXT("integer")};
	const float Cell = FMath::Min((W - 2.f * Margin) / 7.f, Px(220.f)), K = Cell * 0.55f / FMath::Max(W, H);
	for (int32 I = 0; I < 7; I++)
	{
		const adg_viewport V = adg_viewport_compute(static_cast<adg_viewport_mode>(I), W, H, 1920.f, 1080.f);
		float Ax, Ay, Bx, By;
		adg_design_to_screen(&V, 0.f, 0.f, &Ax, &Ay);
		adg_design_to_screen(&V, 1920.f, 1080.f, &Bx, &By);
		const float Ox = Margin + I * Cell + (Cell - W * K) / 2.f, Oy = Y + (Cell - H * K) / 2.f;
		DrawRect(Accent * 0.35f, Ox, Oy, W * K, H * K);
		Outline(Ox + Ax * K, Oy + Ay * K, (Bx - Ax) * K, (By - Ay) * K, Warm);
		Text(Modes[I], Margin + I * Cell, Y + Cell, TextPx(16.f), Muted);
	}
	Y += Cell + TextPx(30.f);
	const adg_insets None{};
	const adg_rect Safe = adg_safe_rect(W, H, &None, 0.05f), Band = adg_hud_band(&Safe, 16.f / 9.f);
	Line(FString::Printf(TEXT("safe area of a TV: %.0f, %.0f; HUD band of 16:9: %.0f wide"), Safe.x, Safe.y, Band.w), Muted, 18.f);
}

void AAppDimensDemoHUD::ApplyQuality(EAppDimensQuality NewQuality)
{
	// TSR comes with the engine. With the plugins of DLSS, FSR or XeSS enabled, ask PickUpscaler which one suits the GPU.
	Quality = NewQuality;
	UAppDimensLibrary::ApplyUpscalerPreset(EAppDimensUpscaler::TSR, Quality);
	const float Preset = UAppDimensLibrary::ScreenPercentage(EAppDimensUpscaler::TSR, Quality) / 100.f;
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) MaxFps->Set(0.f, ECVF_SetByGameSetting);
	adg_governor_init(&Governor, 60.f, 60.f, 30.f, FMath::Min(0.5f, Preset), Preset);
}

void AAppDimensDemoHUD::Upscaling()
{
	Button(TEXT("native"), Quality == EAppDimensQuality::NativeAA);
	Button(TEXT("quality"), Quality == EAppDimensQuality::Quality);
	Button(TEXT("balanced"), Quality == EAppDimensQuality::Balanced);
	Button(TEXT("performance"), Quality == EAppDimensQuality::Performance);
	Button(TEXT("governor"), bGovernor);
	NextRow();
	const float Gpu = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
	if (bGovernor)
	{
		adg_governor_update(&Governor, Gpu);
		IConsoleManager& Console = IConsoleManager::Get();
		if (IConsoleVariable* Percentage = Console.FindConsoleVariable(TEXT("r.ScreenPercentage"))) Percentage->Set(Governor.dynres.scale * 100.f, ECVF_SetByGameSetting);
		if (IConsoleVariable* MaxFps = Console.FindConsoleVariable(TEXT("t.MaxFPS"))) MaxFps->Set(Governor.fps, ECVF_SetByGameSetting);
	}
	const FIntPoint Display(FMath::RoundToInt(Canvas->SizeX), FMath::RoundToInt(Canvas->SizeY));
	const float Scale = bGovernor ? Governor.dynres.scale : UAppDimensLibrary::ScreenPercentage(EAppDimensUpscaler::TSR, Quality) / 100.f;
	const FAppDimensFramePlan Plan = UAppDimensLibrary::PlanFrameGeneration(60.f, 120.f, 2);
	Line(FString::Printf(TEXT("%.0f x %.0f -> %d x %d"), Display.X * Scale, Display.Y * Scale, Display.X, Display.Y), FLinearColor::White, 18.f);
	Line(FString::Printf(TEXT("GPU %.1f ms, scale %.2f"), Gpu, Scale), FLinearColor::White, 18.f);
	Line(FString::Printf(TEXT("frame generation at 120 Hz: render %.0f, show %.0f"), Plan.RenderFps, Plan.DisplayFps), FLinearColor::White, 18.f);
}
