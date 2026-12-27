# Engines

## The window is followed for you

A game should not write the size of its window. Everywhere below the size, the rotation, the split screen, the scale of the
system and the monitor are read from the window, and followed.

| Where | What you write |
|---|---|
| Unity, Unreal, Godot, Jetpack Compose (`AppDimensProvider`) | nothing else |
| Android without Compose | `GameScreen.follow(this)` in `onCreate` |
| GLFW | `adg_window_follow_glfw(&screen, window)` in every frame |
| SDL 2, SDL 3 | `adg_window_follow_sdl(&screen, window)` in every frame |
| raylib (C, C++) | `adg_window_follow_raylib(&screen)` in every frame |
| MonoGame, FNA | `new FollowedWindow(() => new WindowReading(GraphicsDevice.PresentationParameters.BackBufferWidth, GraphicsDevice.PresentationParameters.BackBufferHeight))` |
| Stride | `new FollowedWindow(() => new WindowReading(GraphicsDevice.Presenter.BackBuffer.Width, GraphicsDevice.Presenter.BackBuffer.Height))` |
| Silk.NET | `new FollowedWindow(() => new WindowReading(window.FramebufferSize.X, window.FramebufferSize.Y))` |
| Raylib-cs | `new FollowedWindow(() => new WindowReading(GetRenderWidth(), GetRenderHeight(), GetWindowScaleDPI().X))` |
| any other window | C: `adg_window_update(&screen, w, h, scale, dpi)` · .NET: the same `FollowedWindow`, with its size |

In .NET call `window.Follow()` in every frame: it is true when something changed, and `64f.ASdp()` already gives the new sizes.
`adg_window` and `FollowedWindow` ask for the size in each frame, so no event is missed and no callback of the game is replaced.

```c
#include <GLFW/glfw3.h>
#include <appdimens/window.h>        // after the header of the library that opens the window

adg_window screen;
adg_window_init(&screen);            // screen.surface.param = 720 for a design made at 720p
while (!glfwWindowShouldClose(window)) {
    if (adg_window_follow_glfw(&screen, window)) relayout();
    float hud = adg_ref_px(&screen.metrics, AD_AUTO, 64);
}
```

A size of your own is for what is not a window: a texture, a second view of a split screen, a server, a test.

## Unity
Install the UPM package (`engines/unity/com.bodenberg.appdimens.games`, Unity 2019.4+). `AppDimensScreen` is created
before the first scene and publishes a snapshot whenever `Screen.width/height/dpi/safeArea/fullScreen` change.

| Component | Setup |
|-----------|-------|
| `AppDimensCanvasScaler` | add to each Canvas; author uGUI at 1920×1080; CanvasScaler → Constant Pixel Size (1) or remove |
| `AppDimensSafeArea` | on a full-stretch RectTransform under the Canvas; overscan 0.05 for TV; `maxAspect` 1.777 to keep HUD in 16:9 on ultrawide |
| `AppDimensCamera` | on the camera: Hybrid FOV policy; orthographic cameras get `orthographicSize` |
| `AppDimensDynamicResolution` | cameras with *Allow Dynamic Resolution* |
| `AppDimensFrameGovernor` | instead of the previous one on phones and handhelds: also follows the temperature and lowers the frame rate; turn on *Player Settings ▸ Frame Timing Stats* |
| UI Toolkit | set `PanelSettings.scale = Live.Current.Factor(Strategy.Auto, 0)` in `AppDimensScreen.Changed` |

Code: `64f.ASdp()` (every token as an extension method, like AppDimens.Net), `AppDimensScreen.ASdp(64)`, `Live.Current.Resolve("ftsdp", 24)`, `AppDimensUpscaling.RenderScale(...)`.

Custom strategies in Unity 2021.2+: add the package `https://github.com/bodenberg/appdimens-games.git?path=/dotnet/dropin/AppDimensGames`.
Example app: open [`engines/unity/demo`](../engines/unity/demo) and press Play.

## Unreal Engine 5
Copy `engines/unreal/AppDimens` to `Plugins/`. Set *User Interface ▸ DPI Scale Rule = Custom* with
`AppDimensDPIScalingRule`; configure *Plugins ▸ AppDimens* (reference short side, strategy). Blueprint nodes live under
*AppDimens* (sizes `Sdp`, `Hdp`, `Wdp`, `ASdp`, `Ssp`, `ASsp`, `LOGSsp`, `FTSdp`, `FLSdp`, `LOGSdp`, any token with
`ResolveToken("hdpLwa", v)`; `HorizontalFovForAspect`, `ApplyUpscalerPreset`, `RenderResolution`, `MipBias`, `LodDistance`).
`UAppDimensSubsystem::OnChanged` fires on game-viewport resize. Note: UE camera FOV is horizontal; the helper converts.
Example project: [`engines/unreal/Demo`](../engines/unreal/Demo).

## Godot 4
Copy `engines/godot/addons/appdimens`, enable the plugin (adds the `AppDimens` autoload).
- Whole-UI scaling: set *Display ▸ Window ▸ Stretch ▸ Mode = disabled* and `AppDimens.auto_ui_scale = true` (uses
  `Window.content_scale_factor`), or size controls with `AppDimens.asdp(…)` / `AppDimens.font_size(…)` — every family token is a function on the
  autoload (`AppDimens.sdp(64)`, `AppDimens.ftsdpa(24)`, `AppDimens.sdpPh(16)`, `AppDimens.logssp(18)`).
- 3D: `AppDimensGames.apply_camera_fov(camera, HYBRID, 60, 16.0/9.0)`, `configure_3d_scaling(viewport, FSR2, QUALITY)` (FSR needs the
  Forward+ renderer), `AppDimensFrameGovernor` for GPU time and heat.
- Custom strategies (same JSON, formulas and presets as every AppDimens library): `AppDimens.cdp(64, "gameHud")`,
  `AppDimens.cdp(64, "base * pow(sw / 360, 0.8)")`, `AppDimens.csp(18, "readableText")`; load a document with
  `AppDimensStrategy.load_json(text)` or write one in code with `AppDimensStrategy.define("hud", {"axis": "min", "clamp": {"max": 2}})`.
- Physical sizes and auto-size: `AppDimens.metrics.mm_px(9)`, `AppDimensMetrics.resize_fit(12, 40, 1, func(size): return text_fits(size))`.
- Example app: open `engines/godot` and press Play ([`showcase/`](../engines/godot/showcase)).
- Needs Godot 4.2 or newer. Tests: `godot --headless --path engines/godot -s tests/test_runner.gd`.

## Custom C / C++ engines
`add_subdirectory(native)` and link `AppDimens::games_headers` (header-only) or `AppDimens::games` (C ABI + live snapshot).
C++ token calls over the live snapshot: `#include "appdimens/tokens.hpp"` → `appdimens::asdp(64)`, literals
`64_asdp` (`using namespace appdimens::literals`). `appdimens/window.h` [follows the window](#the-window-is-followed-for-you).
Works with SDL2/3, GLFW, raylib, sokol, bgfx, Dear ImGui (`io.FontGlobalScale = factor`, `style.ScaleAllSizes(factor)`).
Example program: [`native/examples/showcase`](../native/examples/showcase).

## .NET engines
`dotnet/AppDimens.Games` (netstandard2.0): MonoGame, FNA, Stride, Godot .NET, Unity. `FollowedWindow` [follows the
window](#the-window-is-followed-for-you), then `64f.ASdp()`, `24f.FTSdp()` … For a size of your own, publish it with
`GameDimens.Publish(new Surface(w, h))`.
Example program: [`dotnet/AppDimens.Games.Showcase`](../dotnet/AppDimens.Games.Showcase).

## Other languages
The shared library exports a C ABI (`appdimens_games_api.h`): Rust (`bindgen`), Zig (`@cImport`), Python (`ctypes`), LuaJIT
FFI, Swift (module map), Java 22 Panama. Bevy/Rust users can also port `games.h` 1:1 (no state, pure functions).
