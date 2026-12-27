package com.example.appdimens.games.sample

import android.content.Context
import android.opengl.GLES20
import android.opengl.GLES30
import android.opengl.GLSurfaceView
import android.opengl.Matrix
import com.appdimens.games.graphics.FrameGovernor
import com.appdimens.games.graphics.FrameInfo
import com.appdimens.games.graphics.FramePlan
import com.appdimens.games.graphics.GlFrame
import com.appdimens.games.graphics.GpuTimer
import com.appdimens.games.graphics.GraphicsApi
import com.appdimens.games.graphics.GraphicsDevice
import com.appdimens.games.graphics.Jitter
import com.appdimens.games.graphics.ShaderParams
import com.appdimens.games.graphics.ThermalMonitor
import com.appdimens.games.graphics.UpscaleQuality
import com.appdimens.games.graphics.Upscaler
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10
import kotlin.math.cos
import kotlin.math.sin

enum class UpscalingMode(val label: String, val upscaler: Upscaler) {
    NATIVE("native", Upscaler.NONE),
    FSR1("FSR 1", Upscaler.FSR1),
    SGSR1("SGSR 1", Upscaler.SGSR1),
    SGSR2("SGSR 2 (temporal)", Upscaler.SGSR2),
    SUPERSAMPLE("supersampling", Upscaler.NONE),
}

data class UpscalingOptions(
    val mode: UpscalingMode = UpscalingMode.SGSR2,
    val quality: UpscaleQuality = UpscaleQuality.QUALITY,
    val frameGeneration: Boolean = true,
    val governor: Boolean = true,
)

/**
 * One rendered frame: scene at the render size → upscaler → [frames] at the display size → screen. With frame generation,
 * the image between the last two rendered frames goes to the screen first and the rendered one on the next refresh.
 */
internal class UpscalingRenderer(context: Context, private val refreshHz: Float) : GLSurfaceView.Renderer {
    @Volatile var options = UpscalingOptions()
    @Volatile var status = ""
        private set
    /** Images shown since the surface was created, and how many of them were generated. For the tests. */
    @Volatile var presented = 0
        private set
    @Volatile var generated = 0
        private set
    /** GL error of the last frame, 0 when there was none. */
    @Volatile var glError = 0
        private set

    private class Target(val format: Int) {
        var texture = 0; var fbo = 0; var w = 0; var h = 0
    }

    private val thermal = ThermalMonitor(context)
    private lateinit var gl: GlFrame
    private lateinit var timer: GpuTimer
    private var device = "?"
    private var scene = 0
    private var sceneFbo = 0
    private val color = Target(GLES30.GL_RGBA8)
    private val motion = Target(GLES30.GL_RG16F)
    private val depth = Target(GLES30.GL_DEPTH_COMPONENT32F)
    private val frames = arrayOf(Target(GLES30.GL_RGBA8), Target(GLES30.GL_RGBA8))

    private var width = 1
    private var height = 1
    private var governor = FrameGovernor(refreshHz, refreshHz)
    private var used = UpscalingOptions()
    private var frame = 0
    private var time = 0f
    private var lastNs = 0L
    private var gpuMs = Float.NaN
    private var restart = true
    /** The rendered frame waits for the next refresh, because a generated one was shown first. */
    private var pending = false
    private var second = 0L
    private var shown = 0

    private val viewProj = FloatArray(16)
    private val previousViewProj = FloatArray(16)
    private val projection = FloatArray(16)
    private val view = FloatArray(16)
    private val jittered = FloatArray(16)

    override fun onSurfaceCreated(unused: GL10?, config: EGLConfig?) {
        // The context is new: every name of the old one is gone.
        (listOf(color, motion, depth) + frames).forEach { it.texture = 0; it.fbo = 0; it.w = 0; it.h = 0 }
        gl = GlFrame()
        timer = GpuTimer()
        val name = GLES20.glGetString(GLES20.GL_RENDERER)
        val best = GraphicsDevice(GraphicsDevice.vendorOf(name), GraphicsApi.OPENGL_ES)
        device = "$name\nbest here: ${best.pickUpscaler()} + ${best.pickFrameGenerator()}"
        scene = program(VERTEX, FRAGMENT)
        sceneFbo = IntArray(1).also { GLES20.glGenFramebuffers(1, it, 0) }[0]
        restart = true
    }

    override fun onSurfaceChanged(unused: GL10?, w: Int, h: Int) {
        width = w.coerceAtLeast(1); height = h.coerceAtLeast(1)
        restart = true
    }

    override fun onDrawFrame(unused: GL10?) {
        if (pending) {
            pending = false
            show(frames[frame and 1])
            count()
            return
        }
        val o = options
        // Two images per rendered frame need a base rate of 40 or more: below it the delay costs more than the motion gives.
        val plan = FramePlan.of(refreshHz / 2, refreshHz, if (o.frameGeneration) 2 else 1, minRenderFps = MIN_BASE_FPS)
        val generate = o.frameGeneration && plan.multiplier == 2
        if (o != used || restart) governor = FrameGovernor(refreshHz, if (generate) plan.renderFps else refreshHz)
        val cut = o != used || restart
        used = o; restart = false

        if (o.governor) {
            governor.updateThermal(thermal.poll())
            governor.update(gpuMs) // NaN when the GPU has no timer: the scale stays
        }
        val scale = if (o.governor) governor.scale else 1f
        val ratio = if (o.mode == UpscalingMode.SUPERSAMPLE) 1f / SUPERSAMPLE else o.mode.upscaler.ratio(o.quality)
        val rw = (width * scale / ratio + 0.5f).toInt().coerceIn(1, MAX_SIZE)
        val rh = (height * scale / ratio + 0.5f).toInt().coerceIn(1, MAX_SIZE)

        val now = System.nanoTime()
        val step = if (lastNs == 0L) 0f else ((now - lastNs) / 1e9f).coerceIn(0f, 0.1f)
        lastNs = now
        time += step
        frame++

        val temporal = o.mode.upscaler.isTemporal
        val info = FrameInfo(rw, rh, width, height, if (temporal) Jitter.of(frame, rw, rh, width) else Jitter.NONE, verticalFovRad = FOV, reset = cut)
        timer.begin()
        drawScene(info, time - step)

        val out = frames[frame and 1]
        resize(out, width, height)
        when {
            temporal -> {
                val back = ShaderParams.reprojection(GraphicsApi.OPENGL_ES, viewProj, previousViewProj)
                gl.sharpen(gl.temporal(info, back, still = false, color.texture, depth.texture, motion.texture), width, height, 0.5f, out.fbo)
            }
            o.mode == UpscalingMode.SUPERSAMPLE -> gl.downscale(color.texture, rw, rh, rw, rh, out.fbo, 0, 0, width, height)
            // The governor can also lower the native mode, and then it needs an upscaler as well.
            else -> gl.upscale(if (o.mode.upscaler == Upscaler.NONE) Upscaler.SGSR1 else o.mode.upscaler, color.texture, rw, rh, rw, rh, out.fbo, 0, 0, width, height, 0.3f)
        }

        val before = frames[frame and 1 xor 1]
        if (generate && !cut && before.w == width && before.h == height && !FramePlan.shouldSkipGeneration(false, false, step * 1000, 1000 / plan.renderFps)) {
            val vectors = if (temporal) 0 else motion.texture
            gl.beginInterpolation(info, vectors)
            gl.interpolate(info, plan.phase(1), before.texture, out.texture, depth.texture, 0, 0, 0, width, height, vectors)
            pending = true
            generated++
        } else {
            show(out)
        }
        gpuMs = timer.end().let { if (it.isNaN()) gpuMs else it }
        glError = GLES20.glGetError()
        count("$rw × $rh → $width × $height", plan)
    }

    private fun count(sizes: String? = null, plan: FramePlan? = null) {
        presented++
        shown++
        val now = System.nanoTime()
        if (sizes != null && plan != null && now - second > 500_000_000L) {
            val fps = shown * 1e9f / (now - second)
            status = "$device\n$sizes\n${"%.0f".format(fps)} images/s, ${if (used.frameGeneration) "x${plan.multiplier}" else "x1"} of ${"%.0f".format(refreshHz)} Hz\n" +
                (if (gpuMs.isNaN()) "no GPU timer" else "GPU ${"%.1f".format(gpuMs)} ms") +
                ", scale ${"%.2f".format(governor.scale)}, heat ${"%.2f".format(governor.thermal)}"
            second = now
            shown = 0
        }
    }

    private fun drawScene(f: FrameInfo, before: Float) {
        resize(color, f.renderWidth, f.renderHeight)
        resize(motion, f.renderWidth, f.renderHeight)
        resize(depth, f.renderWidth, f.renderHeight)
        camera(before, previousViewProj)
        camera(time, viewProj)
        // Only the matrix that places the pixels is jittered; the motion comes from the two clean ones.
        projection.copyInto(jittered)
        f.jitter.applyTo(GraphicsApi.OPENGL_ES, jittered)
        Matrix.multiplyMM(jittered, 0, jittered.copyOf(), 0, view, 0)

        GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, sceneFbo)
        GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_COLOR_ATTACHMENT0, GLES20.GL_TEXTURE_2D, color.texture, 0)
        GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES30.GL_COLOR_ATTACHMENT1, GLES20.GL_TEXTURE_2D, motion.texture, 0)
        GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_DEPTH_ATTACHMENT, GLES20.GL_TEXTURE_2D, depth.texture, 0)
        GLES30.glDrawBuffers(2, intArrayOf(GLES20.GL_COLOR_ATTACHMENT0, GLES30.GL_COLOR_ATTACHMENT1), 0)
        GLES20.glViewport(0, 0, f.renderWidth, f.renderHeight)
        GLES20.glEnable(GLES20.GL_DEPTH_TEST)
        GLES20.glDepthFunc(GLES20.GL_LESS)
        GLES20.glDepthMask(true)
        GLES30.glClearBufferfv(GLES30.GL_COLOR, 0, floatArrayOf(0.42f, 0.62f, 0.82f, 1f), 0)
        // 65504 = "only the camera moves here": the upscaler takes the motion from the matrices.
        GLES30.glClearBufferfv(GLES30.GL_COLOR, 1, floatArrayOf(65504f, 65504f, 0f, 0f), 0)
        GLES30.glClearBufferfv(GLES30.GL_DEPTH, 0, floatArrayOf(1f), 0)
        GLES20.glUseProgram(scene)
        GLES20.glUniformMatrix4fv(GLES20.glGetUniformLocation(scene, "uJittered"), 1, false, jittered, 0)
        GLES20.glUniformMatrix4fv(GLES20.glGetUniformLocation(scene, "uNow"), 1, false, viewProj, 0)
        GLES20.glUniformMatrix4fv(GLES20.glGetUniformLocation(scene, "uBefore"), 1, false, previousViewProj, 0)
        GLES20.glUniform2f(GLES20.glGetUniformLocation(scene, "uTime"), time, before)
        GLES30.glDrawArraysInstanced(GLES20.GL_TRIANGLES, 0, 36, 1 + GRID * GRID)
    }

    private fun camera(t: Float, out: FloatArray) {
        Matrix.perspectiveM(projection, 0, Math.toDegrees(FOV.toDouble()).toFloat(), width.toFloat() / height, 0.3f, 80f)
        Matrix.setLookAtM(view, 0, 13f * cos(t * 0.2f), 6f, 13f * sin(t * 0.2f), 0f, 1.2f, 0f, 0f, 1f, 0f)
        Matrix.multiplyMM(out, 0, projection, 0, view, 0)
    }

    private fun show(t: Target) {
        GLES20.glBindFramebuffer(GLES30.GL_READ_FRAMEBUFFER, t.fbo)
        GLES20.glBindFramebuffer(GLES30.GL_DRAW_FRAMEBUFFER, 0)
        GLES30.glBlitFramebuffer(0, 0, t.w, t.h, 0, 0, width, height, GLES20.GL_COLOR_BUFFER_BIT, GLES20.GL_NEAREST)
    }

    private fun resize(t: Target, w: Int, h: Int) {
        if (t.w == w && t.h == h) return
        if (t.texture != 0) GLES20.glDeleteTextures(1, intArrayOf(t.texture), 0)
        t.texture = IntArray(1).also { GLES20.glGenTextures(1, it, 0) }[0]
        t.w = w; t.h = h
        GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, t.texture)
        GLES30.glTexStorage2D(GLES20.GL_TEXTURE_2D, 1, t.format, w, h)
        if (t in frames) {
            if (t.fbo == 0) t.fbo = IntArray(1).also { GLES20.glGenFramebuffers(1, it, 0) }[0]
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, t.fbo)
            GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_COLOR_ATTACHMENT0, GLES20.GL_TEXTURE_2D, t.texture, 0)
        }
    }

    private fun program(vertex: String, fragment: String): Int {
        val p = GLES20.glCreateProgram()
        for ((type, source) in listOf(GLES20.GL_VERTEX_SHADER to vertex, GLES20.GL_FRAGMENT_SHADER to fragment)) {
            val s = GLES20.glCreateShader(type)
            GLES20.glShaderSource(s, source)
            GLES20.glCompileShader(s)
            GLES20.glAttachShader(p, s)
            GLES20.glDeleteShader(s)
        }
        GLES20.glLinkProgram(p)
        val ok = IntArray(1).also { GLES20.glGetProgramiv(p, GLES20.GL_LINK_STATUS, it, 0) }
        check(ok[0] != 0) { GLES20.glGetProgramInfoLog(p) }
        return p
    }

    private companion object {
        const val FOV = 0.9f
        const val GRID = 12
        const val SUPERSAMPLE = 1.5f
        const val MAX_SIZE = 4096
        /** 60 Hz phones generate from 30 here, only to have something to see; a game should keep the default of 40. */
        const val MIN_BASE_FPS = 30f

        const val VERTEX = """#version 300 es
precision highp float;
uniform mat4 uJittered, uNow, uBefore;
uniform vec2 uTime;
out vec3 vCube;
flat out vec3 vNormal;
flat out vec3 vColor;
out vec4 vNow, vBefore;
float hash(float n) { return fract(sin(n * 12.9898) * 43758.5453); }
vec3 place(vec3 p, float id, float t) {
    if (id < 0.5) return vec3(p.x * 24.0, p.y * 0.1 - 0.1, p.z * 24.0);
    float x = mod(id - 1.0, 12.0) - 5.5, z = floor((id - 1.0) / 12.0) - 5.5;
    float r = hash(id);
    if (r > 0.8) { // spinning and jumping
        float a = t * (1.0 + 2.0 * r);
        p.xz = mat2(cos(a), sin(a), -sin(a), cos(a)) * p.xz;
        return p * 0.45 + vec3(x * 1.7, 1.0 + 0.8 * abs(sin(t * 2.0 + id)), z * 1.7);
    }
    float h = 0.2 + 1.6 * r * r;
    return p * vec3(0.5, h, 0.5) + vec3(x * 1.7, h, z * 1.7);
}
void main() {
    int face = gl_VertexID / 6, corner = gl_VertexID % 6;
    vec2 q = vec2(corner == 1 || corner == 2 || corner == 4 ? 1.0 : -1.0, corner == 2 || corner == 4 || corner == 5 ? 1.0 : -1.0);
    float side = (face & 1) == 0 ? 1.0 : -1.0;
    vec3 p = face < 2 ? vec3(side, q) : face < 4 ? vec3(q.x, side, q.y) : vec3(q, side);
    float id = float(gl_InstanceID);
    vec3 centre = place(vec3(0.0), id, uTime.x);
    vec3 n = face < 2 ? vec3(side, 0.0, 0.0) : face < 4 ? vec3(0.0, side, 0.0) : vec3(0.0, 0.0, side);
    vNormal = normalize(place(n, id, uTime.x) - centre);
    vCube = id < 0.5 ? p * 12.0 : p;
    vColor = id < 0.5 ? vec3(0.45, 0.55, 0.4) : 0.35 + 0.6 * vec3(hash(id + 1.0), hash(id + 2.0), hash(id + 3.0));
    vec4 world = vec4(place(p, id, uTime.x), 1.0);
    vNow = uNow * world;
    vBefore = uBefore * vec4(place(p, id, uTime.y), 1.0);
    gl_Position = uJittered * world;
}
"""

        const val FRAGMENT = """#version 300 es
precision highp float;
in vec3 vCube;
flat in vec3 vNormal;
flat in vec3 vColor;
in vec4 vNow, vBefore;
layout(location = 0) out vec4 oColor;
layout(location = 1) out vec4 oMotion;
void main() {
    vec3 g = abs(fract(vCube * 2.0) - 0.5);
    float line = step(0.44, max(min(g.x, g.y), min(max(g.x, g.y), g.z))); // the middle one: the largest is the face itself
    float light = 0.45 + 0.55 * max(dot(vNormal, normalize(vec3(0.5, 0.8, 0.3))), 0.0);
    oColor = vec4(vColor * light * (1.0 - 0.35 * line), 1.0);
    // From the current to the previous position, in texture units.
    oMotion = vec4((vBefore.xy / vBefore.w - vNow.xy / vNow.w) * 0.5, 0.0, 0.0);
}
"""
    }
}
