# Unreal example app

Open `AppDimensDemo.uproject` with Unreal Engine 5.4 or newer (let it build the module) and press Play. It shows every
strategy, custom strategies (code, formula and the JSON in `Content/Strategies`), resize, physical units, text and its
accessibility scale, viewports and the safe area, and TSR with presets and the governor over a 3D scene.

`AppDimensDemoHUD` has the sizes and the upscaling, `AppDimensDemoGameMode` the 3D scene and the field of view. For UMG, the
project already uses `AppDimensDPIScalingRule`: author the widgets at 1080p.

The CI compiles these files against stubs of the engine (`../tests`) and draws every page on them. It has no Unreal Engine,
so it does not run the real thing.
