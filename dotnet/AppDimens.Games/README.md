# AppDimens Games for .NET

Responsive sizes for game HUDs and menus, viewports, cameras and upscaling decisions. Pure managed code without dependencies
(.NET Standard 2.0 and .NET 8), for MonoGame, FNA, Stride, Godot .NET, raylib and any other renderer.

```csharp
using AppDimens.Games;

// once: where the size is. In MonoGame and FNA:
var window = new FollowedWindow(() => new WindowReading(GraphicsDevice.PresentationParameters.BackBufferWidth,
                                                      GraphicsDevice.PresentationParameters.BackBufferHeight));

// in every frame: resize, full screen, rotation and another monitor are seen by themselves
if (window.Follow()) Relayout();
float button = 64f.ASdp();   // 64 px at 1080p, in the pixels of this window
float title  = 24f.FTSdp();
```

`window.ReferencePx` is the short side of the resolution you design for (1080), and `window.FontScale` the text size that the
player chose. Other libraries: [the line for each one](https://github.com/bodenberg/appdimens-games/blob/main/DOCUMENTATION/ENGINES.md#the-window-is-followed-for-you).

- 13 scaling strategies, physical units and auto-resize; your own strategies are in
  [`AppDimens.Games.Custom`](https://www.nuget.org/packages/AppDimens.Games.Custom)
- viewports and projections for OpenGL, Vulkan, Direct3D and Metal, field of view, safe areas
- which upscaler and frame generator suits the GPU, render sizes, jitter, frame pacing, a governor for GPU time and heat
- GLSL sources of FSR 1, Snapdragon GSR 1 and 2, downscaling and frame interpolation (`GameShaders`)

[Guide](https://github.com/bodenberg/appdimens-games/blob/main/DOCUMENTATION/CSHARP-UNITY.md) ·
[Upscaling](https://github.com/bodenberg/appdimens-games/blob/main/DOCUMENTATION/UPSCALING.md) ·
[Example app](https://github.com/bodenberg/appdimens-games/tree/main/dotnet/AppDimens.Games.Showcase)

Apache-2.0. The shaders of FSR 1 (MIT) and Snapdragon GSR (BSD-3) carry their notices in `licenses/`.
