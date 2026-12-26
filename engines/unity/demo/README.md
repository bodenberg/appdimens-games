# Unity example app

Open this folder with Unity 2021.2 or newer and press Play in any scene, even the empty one: `Showcase.cs` creates everything.
It shows every strategy, custom strategies (code, formula and the JSON in `Assets/Resources`), resize, physical units, text
and its accessibility scale, viewports and the safe area, and a 3D scene (`ShowcaseWorld.cs`) with a render scale per preset
and the governor.

It uses the built-in render pipeline and `OnGUI`, so it needs no other package. In a game with URP or HDRP,
`AppDimensUpscaling.ApplyToPipeline` sets the render scale and the pipeline does the upscaling.

The CI compiles these files against stubs of the Unity API (`../tests`). It has no Unity licence, so it does not run them.
