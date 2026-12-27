# AppDimens Games — custom strategies for .NET

Write your own scaling strategy for HUDs, menus and text, by code, formula text or JSON. No dependencies (.NET Standard 2.1 and
.NET 8). Works by itself or next to [`AppDimens.Games`](https://www.nuget.org/packages/AppDimens.Games).

```csharp
using AppDimensGames;
using AppDimensGames.Custom;

// on start and on every resize: size in logical units (pixels / scale), DPI (160 = scale 1)
Screen.Update(width / scale, height / scale, 160f * scale);

var hud = CustomGames.CustomScaleStrategy(s => s.Clamp(s.Width / 360f, 0.85f, 1.8f));
float button = 64f.CdpPx(hud);                              // pixels
float title  = 24f.CdpPx("base * pow(sw / 360, 0.8)");      // the same from text, for JSON or remote settings
```

[Guide](https://github.com/bodenberg/appdimens-games/blob/main/DOCUMENTATION/strategies/custom.md) ·
[Example app](https://github.com/bodenberg/appdimens-games/tree/main/dotnet/AppDimens.Games.Showcase) · Apache-2.0
