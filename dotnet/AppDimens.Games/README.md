# AppDimens Games for .NET

Responsive sizes for game HUDs and menus, viewports, cameras and upscaling decisions. Pure managed code without dependencies
(.NET Standard 2.0 and .NET 8), for MonoGame, FNA, Stride, Godot .NET, raylib and any other renderer.

```csharp
using AppDimens.Games;

// on start and on every resize: window in pixels, short side of the design, DPI
GameDimens.Publish(new Surface(width, height, ScaleMode.Reference, 1080f) { Dpi = dpi });

float button = 64f.ASdp();   // 64 px at 1080p, in the pixels of this window
float title  = 24f.FTSdp();
```

- 13 scaling strategies, physical units and auto-resize; your own strategies are in
  [`AppDimens.Games.Custom`](https://www.nuget.org/packages/AppDimens.Games.Custom)
- viewports and projections for OpenGL, Vulkan, Direct3D and Metal, field of view, safe areas
- which upscaler and frame generator suits the GPU, render sizes, jitter, frame pacing, a governor for GPU time and heat
- GLSL sources of FSR 1, Snapdragon GSR 1 and 2, downscaling and frame interpolation (`GameShaders`)

[Guide](https://github.com/bodenberg/appdimens-games/blob/main/DOCUMENTATION/CSHARP-UNITY.md) ·
[Upscaling](https://github.com/bodenberg/appdimens-games/blob/main/DOCUMENTATION/UPSCALING.md) ·
[Example app](https://github.com/bodenberg/appdimens-games/tree/main/dotnet/AppDimens.Games.Showcase)

Apache-2.0. The shaders of FSR 1 (MIT) and Snapdragon GSR (BSD-3) carry their notices in `licenses/`.
