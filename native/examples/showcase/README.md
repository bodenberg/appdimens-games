# C++ example app

Shows every strategy, custom strategies (code, formula and the JSON in `strategies.json`), resize, physical units, text and
its accessibility scale, viewports, safe area and field of view, and a 3D scene with upscaling, frame generation and the
governor. `scene.cpp` is the part to copy into an OpenGL renderer.

```sh
cmake -S native/examples/showcase -B build && cmake --build build
build/showcase                  # resize the window, change the scale mode and the text size at the bottom
build/showcase --check pictures # draws every page at 1920x1080, 1080x1920, 2560x1080 and 3840x2160 and saves them
```

It draws with [raylib](https://www.raylib.com) 5.5 (zlib licence), which CMake downloads. On Linux it needs the development
files of X11, Xrandr, Xinerama, Xcursor, Xi and OpenGL.
