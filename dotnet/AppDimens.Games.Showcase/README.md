# .NET example app

Every strategy, custom strategies (code, formula and the JSON in `strategies.json`), resize, physical units, text and its
accessibility scale, viewports, safe area and field of view, and a 3D scene with FSR 1, SGSR 1, supersampling and the
governor. `Scene.cs` is the part to copy.

```sh
dotnet run --project dotnet/AppDimens.Games.Showcase                      # opens a window
dotnet run --project dotnet/AppDimens.Games.Showcase -- --check pictures  # draws and checks every page, saves them
```

It draws with [Raylib-cs](https://github.com/raylib-cs/raylib-cs) (zlib licence), which has native libraries for Windows,
macOS and Linux x64. SGSR 2 and generated frames need motion vectors, which raylib does not produce: the
[C++ example](../../native/examples/showcase) renders them, and `GameShaders` with `ShaderParameters.Temporal` and
`ShaderParameters.Interpolate` hold the same shaders and values for your renderer.
