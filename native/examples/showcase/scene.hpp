// A small 3D scene rendered at a lower resolution, upscaled, with generated frames in between.
#pragma once
#include "glad.h"
#include <string>
#include "appdimens/graphics.h"
#include "appdimens/gl_frame.h"

enum class Mode { Native, Fsr1, Sgsr1, Sgsr2, Supersample, Count };
const char *mode_name(Mode m);

struct SceneOptions {
    Mode mode = Mode::Sgsr2;
    adg_upscale_quality quality = ADG_Q_QUALITY;
    bool generate = true, governor = true;
};

class Scene {
public:
    /** Needs a current OpenGL 3.3 context. Returns false and fills `error` when a shader does not compile. */
    bool init(float refresh_hz);
    void shutdown();
    /** Draws one image into `fbo`. `seconds` is the time since the last call. */
    void present(const SceneOptions &options, GLuint fbo, int width, int height, float seconds);

    std::string error, status;
    int presented = 0, generated = 0;

private:
    struct Target { GLuint texture = 0, fbo = 0; int w = 0, h = 0; };
    void target(Target &t, GLenum format, int w, int h, bool framebuffer);
    void draw_scene(const adg_frame &f, float before);
    void camera(float t, int width, int height, float projection[16], float view[16], float view_proj[16]) const;
    void show(const Target &t, GLuint fbo) const;

    adg_gl gl{};
    adg_device device{};
    GLuint program = 0, vao = 0, scene_fbo = 0, timer = 0;
    bool timer_open = false;
    Target color, motion, depth, frames[2];
    adg_governor governor{};
    SceneOptions used;
    float refresh = 60, time = 0, elapsed = 0, gpu_ms = 0;
    float view_proj[16]{}, previous_view_proj[16]{};
    int frame = 0;
    bool restart = true, pending = false;
};
