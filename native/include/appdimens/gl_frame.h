/*
 * AppDimens Games — upscaling, downscaling and frame interpolation for OpenGL ES 3.0+, WebGL 2 and OpenGL 3.3+.
 * Version 3.3.0 · Apache-2.0 (FSR 1 shaders: MIT, SGSR shaders: BSD-3-Clause; see shaders_gl.h)
 * https://github.com/bodenberg/appdimens-games
 *
 * Include your OpenGL header or loader first (GLES3/gl3.h, glad, GLEW…), then this file. Needs a current context.
 *
 *   adg_gl gl;
 *   if (!adg_gl_init(&gl, "#version 300 es\n")) puts(gl.error);
 *   adg_gl_spatial(&gl, ADG_UPSCALER_SGSR, scene, rw, rh, tex_w, tex_h, 0, 0, 0, w, h, 0);
 *
 * Every call changes: program, vertex array, draw framebuffer, viewport, texture and sampler of units 0-4 (left at 0),
 * and turns blend, depth test, cull, scissor and stencil test off. Restore what your renderer needs.
 */
#ifndef APPDIMENS_GL_FRAME_H
#define APPDIMENS_GL_FRAME_H

#include <string.h>
#include "graphics.h"
#include "shaders_gl.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { ADG_GL_EASU = 0, ADG_GL_RCAS, ADG_GL_SGSR1, ADG_GL_CONVERT, ADG_GL_TEMPORAL, ADG_GL_DOWNSCALE, ADG_GL_TILES, ADG_GL_INTERPOLATE, ADG_GL_PROGRAMS };

typedef struct adg_gl_target { GLuint texture; GLsizei w, h; GLenum format; } adg_gl_target;

typedef struct adg_gl {
    GLuint program[ADG_GL_PROGRAMS];
    GLint params[ADG_GL_PROGRAMS];
    GLuint vao, fbo, nearest, linear;
    adg_gl_target scratch, motion_edge[2], tiles, history[2];
    int history_index, history_valid;
    char error[512];        /* why the last call that returned 0 failed */
} adg_gl;

AD_FN GLuint adg__gl_compile(adg_gl *g, GLenum type, const char *version, const char *source) {
    const GLuint s = glCreateShader(type);
    const char *parts[2];
    GLint ok = 0;
    parts[0] = version; parts[1] = source;
    glShaderSource(s, 2, parts, NULL);
    glCompileShader(s);
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(s, (GLsizei)sizeof g->error, NULL, g->error); glDeleteShader(s); return 0; }
    return s;
}

AD_FN void adg_gl_shutdown(adg_gl *g) {
    for (int i = 0; i < ADG_GL_PROGRAMS; i++) if (g->program[i]) glDeleteProgram(g->program[i]);
    if (g->vao) glDeleteVertexArrays(1, &g->vao);
    if (g->fbo) glDeleteFramebuffers(1, &g->fbo);
    if (g->nearest) glDeleteSamplers(1, &g->nearest);
    if (g->linear) glDeleteSamplers(1, &g->linear);
    if (g->scratch.texture) glDeleteTextures(1, &g->scratch.texture);
    if (g->tiles.texture) glDeleteTextures(1, &g->tiles.texture);
    for (int i = 0; i < 2; i++) {
        if (g->history[i].texture) glDeleteTextures(1, &g->history[i].texture);
        if (g->motion_edge[i].texture) glDeleteTextures(1, &g->motion_edge[i].texture);
    }
    memset(g, 0, sizeof *g);
}

/** Forget every object without deleting it: call it when the context was lost (Android pause), then adg_gl_init(). */
AD_INLINE void adg_gl_context_lost(adg_gl *g) { memset(g, 0, sizeof *g); }

/** `version`: "#version 300 es\n", "#version 310 es\n#define ADG_GATHER 1\n" or "#version 330 core\n". Returns 1, or 0 with `error`. */
AD_FN int adg_gl_init(adg_gl *g, const char *version) {
    static const char *const names[6] = {"uColor", "uMotionEdge", "uHistory", "uMotionBefore", "uPrevious", "uCurrent"};
    static const GLint units[6] = {0, 1, 2, 3, 0, 1};
    const char *sources[ADG_GL_PROGRAMS];
    GLuint vs, samplers[2];
    memset(g, 0, sizeof *g);
    sources[ADG_GL_EASU] = adg_glsl_fsr1_easu; sources[ADG_GL_RCAS] = adg_glsl_fsr1_rcas;
    sources[ADG_GL_SGSR1] = adg_glsl_sgsr1; sources[ADG_GL_CONVERT] = adg_glsl_sgsr2_convert;
    sources[ADG_GL_TEMPORAL] = adg_glsl_sgsr2_upscale; sources[ADG_GL_DOWNSCALE] = adg_glsl_downscale;
    sources[ADG_GL_TILES] = adg_glsl_motion_tiles; sources[ADG_GL_INTERPOLATE] = adg_glsl_interpolate;
    vs = adg__gl_compile(g, GL_VERTEX_SHADER, version, adg_glsl_fullscreen);
    if (!vs) return 0;
    for (int i = 0; i < ADG_GL_PROGRAMS; i++) {
        const GLuint fs = adg__gl_compile(g, GL_FRAGMENT_SHADER, version, sources[i]);
        GLint ok = 0;
        GLuint p;
        if (!fs) break;
        p = g->program[i] = glCreateProgram();
        glAttachShader(p, vs); glAttachShader(p, fs);
        glLinkProgram(p);
        glDeleteShader(fs);
        glGetProgramiv(p, GL_LINK_STATUS, &ok);
        if (!ok) { glGetProgramInfoLog(p, (GLsizei)sizeof g->error, NULL, g->error); break; }
        g->params[i] = glGetUniformLocation(p, "uParam");
        glUseProgram(p);
        for (int k = 0; k < 6; k++) glUniform1i(glGetUniformLocation(p, names[k]), units[k]);
        if (i == ADG_GL_CONVERT) { glUniform1i(glGetUniformLocation(p, "uDepth"), 0); glUniform1i(glGetUniformLocation(p, "uMotion"), 1); }
        if (i == ADG_GL_INTERPOLATE) {
            glUniform1i(glGetUniformLocation(p, "uMotion"), 2); glUniform1i(glGetUniformLocation(p, "uDepth"), 3);
            glUniform1i(glGetUniformLocation(p, "uTiles"), 4);
        }
    }
    glDeleteShader(vs);
    glUseProgram(0);
    if (g->error[0]) { char keep[sizeof g->error]; memcpy(keep, g->error, sizeof keep); adg_gl_shutdown(g); memcpy(g->error, keep, sizeof keep); return 0; }
    glGenVertexArrays(1, &g->vao);
    glGenFramebuffers(1, &g->fbo);
    glGenSamplers(2, samplers);
    g->nearest = samplers[0]; g->linear = samplers[1];
    for (int i = 0; i < 2; i++) {
        const GLint filter = i ? GL_LINEAR : GL_NEAREST;
        glSamplerParameteri(samplers[i], GL_TEXTURE_MIN_FILTER, filter);
        glSamplerParameteri(samplers[i], GL_TEXTURE_MAG_FILTER, filter);
        glSamplerParameteri(samplers[i], GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glSamplerParameteri(samplers[i], GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glSamplerParameteri(samplers[i], GL_TEXTURE_COMPARE_MODE, GL_NONE);
    }
    return 1;
}

/* Returns 1 when the texture was (re)created, 0 when it already fits. */
AD_FN int adg__gl_target(adg_gl_target *t, GLenum format, uint32_t w, uint32_t h) {
    if (t->texture && t->w == (GLsizei)w && t->h == (GLsizei)h && t->format == format) return 0;
    if (t->texture) glDeleteTextures(1, &t->texture);
    glGenTextures(1, &t->texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, t->texture);
    glTexStorage2D(GL_TEXTURE_2D, 1, format, (GLsizei)w, (GLsizei)h);
    t->w = (GLsizei)w; t->h = (GLsizei)h; t->format = format;
    return 1;
}

AD_INLINE void adg__gl_texture(int unit, GLuint texture, GLuint sampler) {
    glActiveTexture((GLenum)(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindSampler((GLuint)unit, sampler);
}

AD_FN int adg__gl_into(adg_gl *g, const adg_gl_target *t) {
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g->fbo);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->texture, 0);
    glViewport(0, 0, t->w, t->h);
    if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) return 1;
    strcpy(g->error, "this device cannot render to half-float textures (EXT_color_buffer_half_float)");
    return 0;
}

AD_FN void adg__gl_draw(adg_gl *g, int program, const adg_shader_params *p) {
    glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(g->program[program]);
    glUniform4fv(g->params[program], 8, &p->v[0][0]);
    glBindVertexArray(g->vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    glUseProgram(0);
    for (int i = 0; i < 5; i++) adg__gl_texture(i, 0, 0);
    glActiveTexture(GL_TEXTURE0);
}

AD_INLINE void adg__gl_to(GLuint fbo, int x, int y, uint32_t w, uint32_t h) {
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
    glViewport(x, y, (GLsizei)w, (GLsizei)h);
}

/** Contrast-adaptive sharpening (FSR 1 RCAS) at the same size. `color` must not be attached to `fbo`. */
AD_FN void adg_gl_sharpen(adg_gl *g, GLuint color, uint32_t w, uint32_t h, float sharpness, GLuint fbo, int x, int y) {
    adg_shader_params p;
    adg_params_sharpen(&p, w, h, sharpness);
    adg__gl_to(fbo, x, y, w, h);
    adg__gl_texture(0, color, g->nearest);
    adg__gl_draw(g, ADG_GL_RCAS, &p);
}

/**
 * Spatial upscaling of the render_w × render_h area at the origin of `color` (a tex_w × tex_h texture) into a rectangle of
 * `fbo`. `method`: ADG_UPSCALER_SGSR (one pass, made for phones) or ADG_UPSCALER_FSR1 (two passes with sharpening).
 * The image must be anti-aliased and tone-mapped, in sRGB or gamma values.
 */
AD_FN int adg_gl_spatial(adg_gl *g, adg_upscaler method, GLuint color, uint32_t render_w, uint32_t render_h, uint32_t tex_w, uint32_t tex_h,
                         GLuint fbo, int x, int y, uint32_t w, uint32_t h, float sharpness) {
    adg_shader_params p;
    const int fsr = method != ADG_UPSCALER_SGSR, two = fsr && sharpness > 0.0f;
    adg_params_spatial(&p, render_w, render_h, tex_w, tex_h, w, h);
    if (two) {
        adg__gl_target(&g->scratch, GL_RGBA8, w, h);
        if (!adg__gl_into(g, &g->scratch)) return 0;
    } else adg__gl_to(fbo, x, y, w, h);
    adg__gl_texture(0, color, fsr ? g->nearest : g->linear);
    adg__gl_draw(g, fsr ? ADG_GL_EASU : ADG_GL_SGSR1, &p);
    if (two) adg_gl_sharpen(g, g->scratch.texture, w, h, sharpness, fbo, x, y);
    return 1;
}

/** Supersampling resolve and general downscale. `gamma_encoded` = 1 averages light instead of sRGB codes. */
AD_FN void adg_gl_downscale(adg_gl *g, GLuint color, uint32_t render_w, uint32_t render_h, uint32_t tex_w, uint32_t tex_h, int gamma_encoded,
                            GLuint fbo, int x, int y, uint32_t w, uint32_t h) {
    adg_shader_params p;
    adg_params_downscale(&p, render_w, render_h, tex_w, tex_h, w, h);
    p.v[1][2] = gamma_encoded ? 1.0f : 0.0f;
    adg__gl_to(fbo, x, y, w, h);
    adg__gl_texture(0, color, g->nearest);
    adg__gl_draw(g, ADG_GL_DOWNSCALE, &p);
}

/**
 * Temporal upscaling (Snapdragon GSR 2, two fragment passes). Returns the texture with the display-size result, or 0 with
 * `error`; it is valid until the call after the next one. Draw it with adg_gl_sharpen() or your own post-process.
 * `motion` stores current-to-previous vectors in the units declared in `f`. `reproject16` (see adg_reprojection) adds the
 * camera motion where the motion texture holds 65504; pass NULL when `motion` covers every pixel.
 * Render the scene with adg_apply_jitter(). For OpenGL conventions pass f->motion_to_uv_y with +Y DOWN (−1 for vectors in
 * OpenGL texture units, whose Y goes up).
 */
AD_FN GLuint adg_gl_temporal(adg_gl *g, const adg_frame *f, const float *reproject16, int still, GLuint color, GLuint depth, GLuint motion) {
    adg_shader_params p;
    const GLenum format = f->hdr ? GL_RGBA16F : GL_RGBA8;
    int now, made, new_motion;
    now = g->history_index ^ 1;
    new_motion = adg__gl_target(&g->motion_edge[0], GL_RGBA16F, f->render_w, f->render_h);
    new_motion |= adg__gl_target(&g->motion_edge[1], GL_RGBA16F, f->render_w, f->render_h);
    made = adg__gl_target(&g->history[0], format, f->display_w, f->display_h);
    made |= adg__gl_target(&g->history[1], format, f->display_w, f->display_h);
    if (made) g->history_valid = 0;
    adg_params_temporal(&p, f, ADG_GFX_OPENGL_ES, reproject16, still);
    if (!g->history_valid) p.v[6][2] = 1.0f;
    if (new_motion) p.v[7][3] = 1.0f;
    if (!adg__gl_into(g, &g->motion_edge[now])) return 0;
    adg__gl_texture(0, depth, g->nearest);
    adg__gl_texture(1, motion, g->nearest);
    adg__gl_draw(g, ADG_GL_CONVERT, &p);
    if (!adg__gl_into(g, &g->history[now])) return 0;
    adg__gl_texture(0, color, g->nearest);
    adg__gl_texture(1, g->motion_edge[now].texture, g->linear);
    adg__gl_texture(2, g->history[g->history_index].texture, g->linear);
    adg__gl_texture(3, g->motion_edge[g->history_index].texture, g->nearest);
    adg__gl_draw(g, ADG_GL_TEMPORAL, &p);
    g->history_index = now;
    g->history_valid = 1;
    return g->history[now].texture;
}

/** Call once per rendered frame before adg_gl_interpolate(). `motion` = 0 reuses the motion that adg_gl_temporal() resolved
 *  for this frame, camera included. */
AD_FN int adg_gl_interpolate_begin(adg_gl *g, const adg_frame *f, GLuint motion) {
    adg_shader_params p;
    uint32_t tw, th;
    adg_motion_tiles_size(f->render_w, f->render_h, &tw, &th);
    adg__gl_target(&g->tiles, GL_RGBA16F, tw, th);
    adg_params_motion_tiles(&p, f, ADG_GFX_OPENGL_ES);
    if (!motion) p.v[0][2] = p.v[0][3] = -0.5f;
    if (!adg__gl_into(g, &g->tiles)) return 0;
    adg__gl_texture(0, motion ? motion : g->motion_edge[g->history_index].texture, g->nearest);
    adg__gl_draw(g, ADG_GL_TILES, &p);
    return 1;
}

/**
 * Draws the image at `phase` (0 = previous, 1 = current; see adg_framegen_phase) into a rectangle of `fbo`. `previous` and
 * `current` are the finished scenes of the last two rendered frames WITHOUT the HUD, at display size; draw the HUD on top of
 * every presented image. Skip it when adg_should_skip_generation() says so.
 */
AD_FN void adg_gl_interpolate(adg_gl *g, const adg_frame *f, float phase, GLuint previous, GLuint current, GLuint motion, GLuint depth,
                              GLuint fbo, int x, int y, uint32_t w, uint32_t h) {
    adg_shader_params p;
    adg_params_interpolate(&p, f, ADG_GFX_OPENGL_ES, phase);
    if (!motion) p.v[0][2] = p.v[0][3] = -0.5f;
    adg__gl_to(fbo, x, y, w, h);
    adg__gl_texture(0, previous, g->linear);
    adg__gl_texture(1, current, g->linear);
    adg__gl_texture(2, motion ? motion : g->motion_edge[g->history_index].texture, g->nearest);
    adg__gl_texture(3, depth, g->nearest);
    adg__gl_texture(4, g->tiles.texture, g->nearest);
    adg__gl_draw(g, ADG_GL_INTERPOLATE, &p);
}

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* APPDIMENS_GL_FRAME_H */
