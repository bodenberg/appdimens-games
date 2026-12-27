/*
 * AppDimens Games: the window is read and followed for you (C99, header-only, C++ compatible).
 *
 * Include it after the header of the library that opens the window (GLFW, SDL 2, SDL 3 or raylib):
 *
 *     #include <GLFW/glfw3.h>
 *     #include <appdimens/window.h>
 *
 *     adg_window screen;
 *     adg_window_init(&screen);
 *     while (running) {
 *         if (adg_window_follow_glfw(&screen, window)) relayout();     // true in the first frame and after each change
 *         float hud = adg_ref_px(&screen.metrics, AD_AUTO, 64);
 *     }
 *
 * It asks for the size in every frame, so it needs no event and takes no callback from the game. It sees everything that
 * changes the picture: resize, full screen, rotation, split screen, and a move to a monitor with another scale or DPI.
 * With the shared library, pass it on: if (adg_window_follow_…(…)) adg_publish(&screen.metrics.in);
 */
#ifndef APPDIMENS_WINDOW_H
#define APPDIMENS_WINDOW_H

#include "games.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct adg_window {
    /** Yours to change at any time: mode, param (only the short side of the reference, 0 → 1080), font_scale, ui_mode and
     *  multi_window. The size and the DPI are filled in. */
    adg_surface surface;
    float content_scale;  /* what the system reports: 1.5 is 150 %                         */
    ad_metrics metrics;   /* metrics.generation counts the changes; 0 until the first size */
} adg_window;

AD_FN void adg_window_init(adg_window *w) {
    adg_surface_default(&w->surface, 0, 0);
    w->content_scale = 1.0f;
    adg_metrics_from_surface(&w->metrics, &w->surface);
    w->metrics.generation = 0;
}

/** For any other library: call it in every frame with the drawable size in pixels, the scale of the system (0 → 1) and the
 *  physical DPI (0 → unknown). Returns 1 when something changed. A minimized window, of size 0, changes nothing. */
AD_FN int adg_window_update(adg_window *w, float width_px, float height_px, float content_scale, float dpi) {
    adg_surface s;
    ad_metrics next;
    if (!(width_px > 0 && height_px > 0)) return 0;
    if (!(content_scale > 0)) content_scale = 1.0f;
    if (!(dpi > 0)) dpi = 0;
    w->content_scale = content_scale;
    w->surface.width_px = width_px; w->surface.height_px = height_px; w->surface.dpi = dpi;
    s = w->surface;
    if (s.mode == ADG_SCALE_CONTENT) s.param = content_scale;
    else if (s.mode == ADG_SCALE_DPI) s.param = dpi > 0 ? dpi : 160.0f * content_scale;
    adg_metrics_from_surface(&next, &s);
    if (w->metrics.generation > 0 && ad_metrics_same(&w->metrics, &next)) return 0;
    next.generation = w->metrics.generation + 1;
    w->metrics = next;
    return 1;
}

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* APPDIMENS_WINDOW_H */

/* ── GLFW 3.3 or later ─────────────────────────────────────────────────────────── */
#if defined(GLFW_VERSION_MAJOR) && !defined(APPDIMENS_WINDOW_GLFW)
#define APPDIMENS_WINDOW_GLFW
/** The monitor that shows most of the window. glfwGetWindowMonitor only answers in full screen. */
static inline GLFWmonitor *adg__glfw_monitor(GLFWwindow *window) {
    GLFWmonitor *best = glfwGetWindowMonitor(window), **all;
    int n = 0, i, x, y, w, h;
    long most = 0;
    if (best) return best;
    glfwGetWindowPos(window, &x, &y);
    glfwGetWindowSize(window, &w, &h);
    all = glfwGetMonitors(&n);
    for (i = 0; i < n; i++) {
        const GLFWvidmode *v = glfwGetVideoMode(all[i]);
        int mx, my;
        long cx, cy;
        if (!v) continue;
        glfwGetMonitorPos(all[i], &mx, &my);
        cx = (long)(x + w < mx + v->width ? x + w : mx + v->width) - (x > mx ? x : mx);
        cy = (long)(y + h < my + v->height ? y + h : my + v->height) - (y > my ? y : my);
        if (cx > 0 && cy > 0 && cx * cy > most) { most = cx * cy; best = all[i]; }
    }
    return best ? best : glfwGetPrimaryMonitor();
}

/** Call it in every frame, in the main thread. Returns 1 when something changed. */
static inline int adg_window_follow_glfw(adg_window *screen, GLFWwindow *window) {
    int w = 0, h = 0, points = 0, unused = 0, mm = 0;
    float scale = 1, scale_y = 1, dpi = 0;
    GLFWmonitor *monitor;
    glfwGetFramebufferSize(window, &w, &h);
    if (w <= 0 || h <= 0) return 0;
    glfwGetWindowContentScale(window, &scale, &scale_y);
    glfwGetWindowSize(window, &points, &unused);
    monitor = adg__glfw_monitor(window);
    if (monitor) {
        const GLFWvidmode *v = glfwGetVideoMode(monitor);
        glfwGetMonitorPhysicalSize(monitor, &mm, &unused);
        /* macOS measures the monitor in points: the framebuffer tells how many pixels each one has. */
        if (v && mm > 0 && points > 0) dpi = (float)v->width * (float)w / (float)points * 25.4f / (float)mm;
    }
    return adg_window_update(screen, (float)w, (float)h, scale, dpi);
}
#endif

/* ── SDL 3, and SDL 2.0.1 or later ─────────────────────────────────────────────── */
#if defined(SDL_MAJOR_VERSION) && !defined(APPDIMENS_WINDOW_SDL)
#define APPDIMENS_WINDOW_SDL
/** Call it in every frame, in the main thread. Returns 1 when something changed. */
static inline int adg_window_follow_sdl(adg_window *screen, SDL_Window *window) {
    int w = 0, h = 0;
#if SDL_MAJOR_VERSION >= 3
    float scale;
    if (!SDL_GetWindowSizeInPixels(window, &w, &h)) return 0;
    scale = SDL_GetWindowDisplayScale(window);
    return adg_window_update(screen, (float)w, (float)h, scale, 0); /* SDL 3 does not tell the physical DPI */
#else
    int points = 0, unused = 0;
    float dpi = 0, scale = 1;
#if SDL_VERSION_ATLEAST(2, 26, 0)
    SDL_GetWindowSizeInPixels(window, &w, &h);
#else
    if (SDL_GetWindowFlags(window) & SDL_WINDOW_OPENGL) SDL_GL_GetDrawableSize(window, &w, &h);
    else SDL_GetWindowSize(window, &w, &h);
#endif
    SDL_GetWindowSize(window, &points, &unused);
    if (SDL_GetDisplayDPI(SDL_GetWindowDisplayIndex(window), &dpi, NULL, NULL) != 0) dpi = 0;
    if (points > 0 && w > points) scale = (float)w / (float)points;
#if defined(_WIN32)
    else if (dpi > 0) scale = dpi / 96.0f;   /* on Windows this is the scale that the person chose */
#elif defined(__ANDROID__)
    else if (dpi > 0) scale = dpi / 160.0f;
#endif
    return adg_window_update(screen, (float)w, (float)h, scale, dpi);
#endif
}
#endif

/* ── raylib 4 or later ─────────────────────────────────────────────────────────── */
#if defined(RAYLIB_VERSION) && !defined(APPDIMENS_WINDOW_RAYLIB)
#define APPDIMENS_WINDOW_RAYLIB
/** Call it in every frame. Returns 1 when something changed. */
static inline int adg_window_follow_raylib(adg_window *screen) {
    const int monitor = GetCurrentMonitor(), mm = GetMonitorPhysicalWidth(monitor);
    const float scale = GetWindowScaleDPI().x;
    if (IsWindowMinimized()) return 0;
    return adg_window_update(screen, (float)GetRenderWidth(), (float)GetRenderHeight(), scale,
                             mm > 0 ? (float)GetMonitorWidth(monitor) * 25.4f / (float)mm : 0);
}
#endif
