# Godot example app

Open `engines/godot` in Godot 4.2 or newer and press Play. It shows every strategy, custom strategies (code, formula and the
JSON in `strategies.json`), resize, physical units, text and its accessibility scale, viewports and the safe area, and a 3D
scene (`world.gd`) with FSR 1, FSR 2, supersampling and the governor. FSR needs the Forward+ renderer.

```sh
godot --path engines/godot                       # opens the window
godot --path engines/godot -- --check pictures   # draws and checks every page, saves them
```
