package com.appdimens.games.graphics

import android.opengl.GLES20
import android.opengl.GLES30

/**
 * Upscaling, downscaling and frame generation on any OpenGL ES 3.0 phone. Kotlin twin of `appdimens/gl_frame.h`.
 *
 * Create it on the GL thread (`onSurfaceCreated`) and make a new one when the context is lost. Every call changes: program,
 * vertex array, draw framebuffer, viewport, textures and samplers of units 0-4 (left at 0), and turns blend, depth test,
 * cull, scissor and stencil test off.
 *
 * @throws IllegalStateException when a shader does not compile or the context is older than OpenGL ES 3.0.
 */
public class GlFrame {
    private class Target(val format: Int) {
        var texture = 0
        var w = 0
        var h = 0
    }

    private val programs = IntArray(COUNT)
    private val uniforms = IntArray(COUNT)
    private val vao: Int
    private val fbo: Int
    private val nearest: Int
    private val linear: Int
    private var scratch = Target(GLES30.GL_RGBA8)
    private var tiles = Target(GLES30.GL_RGBA16F)
    private val motionEdge = Array(2) { Target(GLES30.GL_RGBA16F) }
    private val history = Array(2) { Target(GLES30.GL_RGBA8) }
    private var historyIndex = 0
    private var historyValid = false
    private val ids = IntArray(2)

    init {
        val version = GLES20.glGetString(GLES20.GL_VERSION).orEmpty()
        val es31 = Regex("""ES (\d+)\.(\d+)""").find(version)?.let { (it.groupValues[1].toInt() to it.groupValues[2].toInt()) }
            ?.let { (major, minor) -> check(major >= 3) { "OpenGL ES 3.0 is needed, this context is $version" }; major > 3 || minor >= 1 } ?: false
        val header = if (es31) "#version 310 es\n#define ADG_GATHER 1\n" else "#version 300 es\n"
        val vertex = compile(GLES20.GL_VERTEX_SHADER, header + GameShaders.FULLSCREEN)
        val sources = arrayOf(
            GameShaders.FSR1_EASU, GameShaders.FSR1_RCAS, GameShaders.SGSR1, GameShaders.SGSR2_CONVERT,
            GameShaders.SGSR2_UPSCALE, GameShaders.DOWNSCALE, GameShaders.MOTION_TILES, GameShaders.INTERPOLATE,
        )
        for (i in sources.indices) {
            val fragment = compile(GLES20.GL_FRAGMENT_SHADER, header + sources[i])
            val p = GLES20.glCreateProgram()
            GLES20.glAttachShader(p, vertex)
            GLES20.glAttachShader(p, fragment)
            GLES20.glLinkProgram(p)
            GLES20.glDeleteShader(fragment)
            GLES20.glGetProgramiv(p, GLES20.GL_LINK_STATUS, ids, 0)
            check(ids[0] != 0) { "AppDimens shader $i: " + GLES20.glGetProgramInfoLog(p) }
            programs[i] = p
            uniforms[i] = GLES20.glGetUniformLocation(p, "uParam")
            GLES20.glUseProgram(p)
            val units = when (i) {
                CONVERT -> mapOf("uDepth" to 0, "uMotion" to 1)
                INTERPOLATE -> mapOf("uPrevious" to 0, "uCurrent" to 1, "uMotion" to 2, "uDepth" to 3, "uTiles" to 4)
                TILES -> mapOf("uMotion" to 0)
                else -> mapOf("uColor" to 0, "uMotionEdge" to 1, "uHistory" to 2, "uMotionBefore" to 3)
            }
            units.forEach { (name, unit) -> GLES20.glUniform1i(GLES20.glGetUniformLocation(p, name), unit) }
        }
        GLES20.glDeleteShader(vertex)
        GLES20.glUseProgram(0)
        GLES30.glGenVertexArrays(1, ids, 0); vao = ids[0]
        GLES20.glGenFramebuffers(1, ids, 0); fbo = ids[0]
        GLES30.glGenSamplers(2, ids, 0); nearest = ids[0]; linear = ids[1]
        for ((sampler, filter) in listOf(nearest to GLES20.GL_NEAREST, linear to GLES20.GL_LINEAR)) {
            GLES30.glSamplerParameteri(sampler, GLES20.GL_TEXTURE_MIN_FILTER, filter)
            GLES30.glSamplerParameteri(sampler, GLES20.GL_TEXTURE_MAG_FILTER, filter)
            GLES30.glSamplerParameteri(sampler, GLES20.GL_TEXTURE_WRAP_S, GLES20.GL_CLAMP_TO_EDGE)
            GLES30.glSamplerParameteri(sampler, GLES20.GL_TEXTURE_WRAP_T, GLES20.GL_CLAMP_TO_EDGE)
        }
    }

    /** Frees every GL object. Call it on the GL thread, or not at all when the context is already gone. */
    public fun release() {
        programs.forEach { GLES20.glDeleteProgram(it) }
        GLES30.glDeleteVertexArrays(1, intArrayOf(vao), 0)
        GLES20.glDeleteFramebuffers(1, intArrayOf(fbo), 0)
        GLES30.glDeleteSamplers(2, intArrayOf(nearest, linear), 0)
        val textures = (listOf(scratch, tiles) + motionEdge + history).map { it.texture }.toIntArray()
        GLES20.glDeleteTextures(textures.size, textures, 0)
    }

    /**
     * Spatial upscaling of the [renderW] × [renderH] area at the origin of [color] (a [texW] × [texH] texture).
     * [Upscaler.SGSR1] is one pass made for phones; [Upscaler.FSR1] adds a second, sharpening pass when [sharpness] > 0.
     * The image must be anti-aliased and tone-mapped, in sRGB or gamma values.
     */
    public fun upscale(
        method: Upscaler, color: Int, renderW: Int, renderH: Int, texW: Int, texH: Int,
        framebuffer: Int, x: Int, y: Int, w: Int, h: Int, sharpness: Float = 0f,
    ) {
        val fsr = method != Upscaler.SGSR1
        val twoPasses = fsr && sharpness > 0f
        if (twoPasses) { resize(scratch, w, h); into(scratch) } else to(framebuffer, x, y, w, h)
        texture(0, color, if (fsr) nearest else linear)
        draw(if (fsr) EASU else SGSR1, ShaderParams.spatial(renderW, renderH, texW, texH, w, h))
        if (twoPasses) sharpen(scratch.texture, w, h, sharpness, framebuffer, x, y)
    }

    /** Contrast-adaptive sharpening (FSR 1 RCAS) at the same size. */
    public fun sharpen(color: Int, w: Int, h: Int, sharpness: Float, framebuffer: Int, x: Int = 0, y: Int = 0) {
        to(framebuffer, x, y, w, h)
        texture(0, color, nearest)
        draw(RCAS, ShaderParams.sharpen(w, h, sharpness))
    }

    /** Resolves supersampling, or any reduction up to 4x per axis, with an exact area average. */
    public fun downscale(
        color: Int, renderW: Int, renderH: Int, texW: Int, texH: Int, framebuffer: Int, x: Int, y: Int, w: Int, h: Int, gammaEncoded: Boolean = true,
    ) {
        to(framebuffer, x, y, w, h)
        texture(0, color, nearest)
        draw(DOWNSCALE, ShaderParams.spatial(renderW, renderH, texW, texH, w, h, gammaEncoded))
    }

    /**
     * Temporal upscaling (Snapdragon GSR 2, on any GPU). Returns the display-size texture, valid until the call after the
     * next one; draw it with [sharpen] or your own post-process. Render the scene with [Jitter.applyTo].
     * [reproject] comes from [ShaderParams.reprojection] and moves the pixels where [motion] holds 65504 (clear value).
     */
    public fun temporal(f: FrameInfo, reproject: FloatArray?, still: Boolean, color: Int, depth: Int, motion: Int): Int {
        val now = historyIndex xor 1
        val format = if (f.hdr) GLES30.GL_RGBA16F else GLES30.GL_RGBA8
        var made = false
        var newMotion = false
        for (i in 0..1) {
            newMotion = resize(motionEdge[i], f.renderWidth, f.renderHeight) || newMotion
            if (history[i].format != format) { drop(history[i]); history[i] = Target(format) }
            made = resize(history[i], f.displayWidth, f.displayHeight) || made
        }
        val p = ShaderParams.temporal(f, GraphicsApi.OPENGL_ES, reproject, still)
        if (made || !historyValid) p[26] = 1f
        if (newMotion) p[31] = 1f
        into(motionEdge[now])
        texture(0, depth, nearest)
        texture(1, motion, nearest)
        draw(CONVERT, p)
        into(history[now])
        texture(0, color, nearest)
        texture(1, motionEdge[now].texture, linear)
        texture(2, history[historyIndex].texture, linear)
        texture(3, motionEdge[historyIndex].texture, nearest)
        draw(TEMPORAL, p)
        historyIndex = now
        historyValid = true
        return history[now].texture
    }

    /** Call once per rendered frame before [interpolate]. [motion] 0 reuses what [temporal] resolved, camera included. */
    public fun beginInterpolation(f: FrameInfo, motion: Int = 0) {
        resize(tiles, (f.renderWidth + 15) / 16, (f.renderHeight + 15) / 16)
        into(tiles)
        texture(0, if (motion != 0) motion else motionEdge[historyIndex].texture, nearest)
        draw(TILES, motionParams(f, 0f, motion))
    }

    /**
     * Draws the image at [phase] between two rendered frames (see [FramePlan.phase]). [previous] and [current] are the
     * finished scenes at display size WITHOUT the HUD; draw the HUD over every image you present.
     */
    public fun interpolate(
        f: FrameInfo, phase: Float, previous: Int, current: Int, depth: Int, framebuffer: Int, x: Int, y: Int, w: Int, h: Int, motion: Int = 0,
    ) {
        to(framebuffer, x, y, w, h)
        texture(0, previous, linear)
        texture(1, current, linear)
        texture(2, if (motion != 0) motion else motionEdge[historyIndex].texture, nearest)
        texture(3, depth, nearest)
        texture(4, tiles.texture, nearest)
        draw(INTERPOLATE, motionParams(f, phase, motion))
    }

    private fun motionParams(f: FrameInfo, phase: Float, motion: Int): FloatArray =
        ShaderParams.interpolate(f, GraphicsApi.OPENGL_ES, phase).also { if (motion == 0) { it[2] = -0.5f; it[3] = -0.5f } }

    private fun compile(type: Int, source: String): Int {
        val s = GLES20.glCreateShader(type)
        GLES20.glShaderSource(s, source)
        GLES20.glCompileShader(s)
        GLES20.glGetShaderiv(s, GLES20.GL_COMPILE_STATUS, ids, 0)
        check(ids[0] != 0) { "AppDimens shader: " + GLES20.glGetShaderInfoLog(s) }
        return s
    }

    private fun drop(t: Target) { if (t.texture != 0) GLES20.glDeleteTextures(1, intArrayOf(t.texture), 0) }

    private fun resize(t: Target, w: Int, h: Int): Boolean {
        if (t.texture != 0 && t.w == w && t.h == h) return false
        drop(t)
        GLES20.glGenTextures(1, ids, 0)
        t.texture = ids[0]; t.w = w; t.h = h
        GLES20.glActiveTexture(GLES20.GL_TEXTURE0)
        GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, t.texture)
        GLES30.glTexStorage2D(GLES20.GL_TEXTURE_2D, 1, t.format, w, h)
        return true
    }

    private fun to(framebuffer: Int, x: Int, y: Int, w: Int, h: Int) {
        GLES20.glBindFramebuffer(GLES30.GL_DRAW_FRAMEBUFFER, framebuffer)
        GLES20.glViewport(x, y, w, h)
    }

    private fun into(t: Target) {
        to(fbo, 0, 0, t.w, t.h)
        GLES20.glFramebufferTexture2D(GLES30.GL_DRAW_FRAMEBUFFER, GLES20.GL_COLOR_ATTACHMENT0, GLES20.GL_TEXTURE_2D, t.texture, 0)
        check(GLES20.glCheckFramebufferStatus(GLES30.GL_DRAW_FRAMEBUFFER) == GLES20.GL_FRAMEBUFFER_COMPLETE) {
            "this phone cannot render to half-float textures (EXT_color_buffer_half_float)"
        }
    }

    private fun texture(unit: Int, id: Int, sampler: Int) {
        GLES20.glActiveTexture(GLES20.GL_TEXTURE0 + unit)
        GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, id)
        GLES30.glBindSampler(unit, sampler)
    }

    private fun draw(program: Int, params: FloatArray) {
        for (state in STATES) GLES20.glDisable(state)
        GLES20.glColorMask(true, true, true, true)
        GLES20.glUseProgram(programs[program])
        GLES20.glUniform4fv(uniforms[program], 8, params, 0)
        GLES30.glBindVertexArray(vao)
        GLES20.glDrawArrays(GLES20.GL_TRIANGLES, 0, 3)
        GLES30.glBindVertexArray(0)
        GLES20.glUseProgram(0)
        for (i in 0..4) texture(i, 0, 0)
        GLES20.glActiveTexture(GLES20.GL_TEXTURE0)
    }

    private companion object {
        const val EASU = 0
        const val RCAS = 1
        const val SGSR1 = 2
        const val CONVERT = 3
        const val TEMPORAL = 4
        const val DOWNSCALE = 5
        const val TILES = 6
        const val INTERPOLATE = 7
        const val COUNT = 8
        val STATES = intArrayOf(GLES20.GL_BLEND, GLES20.GL_DEPTH_TEST, GLES20.GL_CULL_FACE, GLES20.GL_SCISSOR_TEST, GLES20.GL_STENCIL_TEST)
    }
}
