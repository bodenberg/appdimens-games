# AppDimens Games — .NET / C#

| Folder | What |
|---|---|
| [`AppDimens.Games/`](AppDimens.Games) | netstandard2.0 package, pure managed: MonoGame, FNA, Stride, Godot .NET, Unity |
| [`AppDimens.Games.Showcase/`](AppDimens.Games.Showcase) | example app: every strategy, custom, resize, units, text, viewports, upscaling |
| [`AppDimens.Games.Tests/`](AppDimens.Games.Tests) | parity tests (`dotnet run --project dotnet/AppDimens.Games.Tests -c Release`) |
| [`AppDimens.Games.Conformance/`](AppDimens.Games.Conformance) | answers the shared [conformance kit](https://github.com/bodenberg/appdimens/tree/main/conformance) (15,347 cases) with these sources, or with the Unity package (`-p:Unity=true`) |
| [`dropin/AppDimensGames/`](dropin/AppDimensGames) | copy-in sources: single-file core and custom strategies (`AppDimensGamesCustom*.cs`, Unity asmdef) |

Unity users normally take the UPM package in [`../engines/unity`](../engines/unity), which embeds the same core.
Guide: [`../DOCUMENTATION/CSHARP-UNITY.md`](../DOCUMENTATION/CSHARP-UNITY.md).
