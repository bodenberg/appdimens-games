// Draws every page of the example app on the stubs, at several window sizes.
#include "../Demo/Source/AppDimensDemo/AppDimensDemoHUD.h"
#include "../Demo/Source/AppDimensDemo/AppDimensDemoGameMode.h"
#include "AppDimensSubsystem.h"
#include "Engine/Engine.h"
#include <cstdio>
int main() {
    static UEngine engine; GEngine = &engine;
    UAppDimensSubsystem* s = UAppDimensSubsystem::Get();
    FSubsystemCollectionBase c; s->Initialize(c);
    int fails = 0;
    auto check = [&](bool ok, const char* what, FIntPoint at) { if (!ok) { std::printf("FAIL %s at %dx%d\n", what, at.X, at.Y); fails++; } };
    UCanvas canvas; AAppDimensDemoHUD hud; hud.Canvas = &canvas; hud.BeginPlay();
    check(adc_get("brandText") != nullptr, "strategies.json loads", {});
    float before = 0;
    for (const FIntPoint size : {FIntPoint(1920, 1080), FIntPoint(1080, 1920), FIntPoint(3840, 2160), FIntPoint(3440, 1440)}) {
        canvas.SizeX = size.X; canvas.SizeY = size.Y; s->SetViewportSize(size);
        const float now = adc_dp(adc_get("hud"), &s->Metrics(), 100);
        if (size.X == 3840) check(now > before * 1.7f, "a custom strategy follows the window", size);
        before = now;
        for (const char* page : {"Strategies", "Custom", "Resize", "Units", "Text", "Window", "Upscaling"}) {
            hud.NotifyHitBoxClick(FName(UTF8_TO_TCHAR(page)));
            hud.DrawHUD();
            check(hud.Bad == 0 && hud.Written > 10 && hud.Boxes.size() >= 9, page, size);
        }
        for (const char* button : {"text +", "performance", "governor"}) hud.NotifyHitBoxClick(FName(UTF8_TO_TCHAR(button)));
        for (int i = 0; i < 40; i++) hud.DrawHUD();
        for (const char* button : {"text -", "governor"}) hud.NotifyHitBoxClick(FName(UTF8_TO_TCHAR(button)));
    }
    hud.EndPlay(EEndPlayReason::Quit);
    AAppDimensDemoPlayerController player; AAppDimensDemoGameMode mode; mode.BeginPlay(); mode.Tick(0.016f);
    check(player.bShowMouseCursor, "mouse", {});
    std::printf("unreal example: %s\n", fails ? "FAILED" : "OK");
    return fails;
}
