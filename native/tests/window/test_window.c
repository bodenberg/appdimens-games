/* One real window per library: it is resized, and the snapshot must follow. */
#include <math.h>
#include <stdio.h>

#if defined(USE_GLFW)
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "appdimens/window.h"
static GLFWwindow *window;
static int open_window(int w, int h) {
    if (!glfwInit()) return 0;
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    return (window = glfwCreateWindow(w, h, "test", NULL, NULL)) != NULL;
}
static void resize(int w, int h) { glfwSetWindowSize(window, w, h); }
static int frame(adg_window *s) { glfwWaitEventsTimeout(0.01); return adg_window_follow_glfw(s, window); }
static void close_window(void) { glfwDestroyWindow(window); glfwTerminate(); }
#else
#if defined(USE_SDL3)
#include <SDL3/SDL.h>
#define INIT_OK(x) (x)
#define CREATE(w, h) SDL_CreateWindow("test", w, h, SDL_WINDOW_RESIZABLE)
#else
#define SDL_MAIN_HANDLED
#include <SDL.h>
#define INIT_OK(x) ((x) == 0)
#define CREATE(w, h) SDL_CreateWindow("test", 0, 0, w, h, SDL_WINDOW_RESIZABLE)
#endif
#include "appdimens/window.h"
static SDL_Window *window;
static int open_window(int w, int h) { return INIT_OK(SDL_Init(SDL_INIT_VIDEO)) && (window = CREATE(w, h)) != NULL; }
static void resize(int w, int h) { SDL_SetWindowSize(window, w, h); }
static int frame(adg_window *s) { SDL_Event e; while (SDL_PollEvent(&e)) {} SDL_Delay(10); return adg_window_follow_sdl(s, window); }
static void close_window(void) { SDL_DestroyWindow(window); SDL_Quit(); }
#endif

static int failures;
#define CHECK(x) do { if (!(x)) { failures++; printf("line %d: %s\n", __LINE__, #x); } } while (0)

/** Runs frames until the window has this width: the system takes a moment. Returns the changes seen. */
static int wait_for(adg_window *s, int w) {
    int changes = 0, i;
    for (i = 0; i < 300 && (i < 5 || (int)s->surface.width_px != w); i++) changes += frame(s);
    return changes;
}
static int near_to(float a, float b) { return fabsf(a - b) < 0.01f; }

int main(void) {
    adg_window s;
    int i, changes = 0;
    if (!open_window(720, 405)) { printf("no window\n"); return 1; }
    adg_window_init(&s);
    CHECK(s.metrics.generation == 0);
    CHECK(wait_for(&s, 720) >= 1);
    CHECK(near_to(adg_ref_px(&s.metrics, AD_SCALED, 1080), 405));
    for (i = 0; i < 20; i++) changes += frame(&s);
    CHECK(changes == 0); /* nothing moved */

    resize(540, 700);
    CHECK(wait_for(&s, 540) >= 1);
    CHECK(near_to(s.surface.height_px, 700) && near_to(adg_ref_px(&s.metrics, AD_SCALED, 1080), 540));

    /* The settings of the game also take effect in the next frame. */
    s.surface.font_scale = 1.5f;
    CHECK(frame(&s) == 1 && near_to(adg_ref_text_px(&s.metrics, AD_SCALED, 1080), 810));
    s.surface.mode = ADG_SCALE_CONTENT;
    CHECK(frame(&s) == 1 && near_to((float)s.metrics.in.density, s.content_scale));
    s.surface.mode = ADG_SCALE_DPI;
    frame(&s); /* the same as CONTENT when the system does not tell the DPI */
    printf("scale %.2f, %.0f dpi, density %.2f\n", (double)s.content_scale, (double)s.surface.dpi, (double)s.metrics.in.density);
    CHECK(s.metrics.in.density > 0.2f && s.metrics.in.density < 5);
    close_window();

    /* Another monitor, and a minimized window. */
    s.surface.mode = ADG_SCALE_CONTENT;
    CHECK(adg_window_update(&s, 1200, 1800, 2, 0) == 1 && near_to((float)s.metrics.in.density, 2) && near_to((float)s.metrics.in.width, 600));
    CHECK(adg_window_update(&s, 0, 0, 2, 0) == 0 && near_to((float)s.metrics.in.width, 600));
    CHECK(adg_window_update(&s, 1200, 1800, 2, 0) == 0);
    printf("window: %d failures\n", failures);
    return failures != 0;
}
