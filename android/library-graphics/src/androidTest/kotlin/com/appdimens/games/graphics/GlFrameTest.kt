package com.appdimens.games.graphics

import android.opengl.EGL14
import android.opengl.EGLConfig
import android.opengl.EGLExt
import android.opengl.GLES20
import android.opengl.GLES30
import androidx.test.ext.junit.runners.AndroidJUnit4
import java.nio.ByteBuffer
import kotlin.math.log10
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith

/** Draws a scene that can be computed at any size and moment, and compares each technique with the exact image. */
@RunWith(AndroidJUnit4::class)
class GlFrameTest {
    private class Image(val w: Int, val h: Int, buffers: Boolean) {
        val color = tex(GLES30.GL_RGBA8, w, h)
        val motion = if (buffers) tex(GLES30.GL_RG16F, w, h) else 0
        val depth = if (buffers) tex(GLES30.GL_DEPTH_COMPONENT32F, w, h) else 0
        val fbo = IntArray(1).also { GLES20.glGenFramebuffers(1, it, 0) }[0]

        init {
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, fbo)
            GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_COLOR_ATTACHMENT0, GLES20.GL_TEXTURE_2D, color, 0)
            if (buffers) {
                GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES30.GL_COLOR_ATTACHMENT1, GLES20.GL_TEXTURE_2D, motion, 0)
                GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_DEPTH_ATTACHMENT, GLES20.GL_TEXTURE_2D, depth, 0)
                GLES30.glDrawBuffers(2, intArrayOf(GLES20.GL_COLOR_ATTACHMENT0, GLES30.GL_COLOR_ATTACHMENT1), 0)
            }
            assertEquals(GLES20.GL_FRAMEBUFFER_COMPLETE, GLES20.glCheckFramebufferStatus(GLES20.GL_FRAMEBUFFER))
        }

        fun read(): ByteArray {
            val b = ByteBuffer.allocateDirect(w * h * 4)
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, fbo)
            GLES20.glReadPixels(0, 0, w, h, GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, b)
            return ByteArray(w * h * 4).also { b.get(it) }
        }

        private fun tex(format: Int, w: Int, h: Int): Int {
            val id = IntArray(1).also { GLES20.glGenTextures(1, it, 0) }[0]
            GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, id)
            GLES30.glTexStorage2D(GLES20.GL_TEXTURE_2D, 1, format, w, h)
            return id
        }
    }

    private var scene = 0
    private lateinit var gl: GlFrame

    @Before fun context() {
        val display = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY)
        assertTrue(EGL14.eglInitialize(display, IntArray(1), 0, IntArray(1), 0))
        val configs = arrayOfNulls<EGLConfig>(1)
        val wanted = intArrayOf(
            EGL14.EGL_RENDERABLE_TYPE, EGLExt.EGL_OPENGL_ES3_BIT_KHR, EGL14.EGL_SURFACE_TYPE, EGL14.EGL_PBUFFER_BIT,
            EGL14.EGL_RED_SIZE, 8, EGL14.EGL_GREEN_SIZE, 8, EGL14.EGL_BLUE_SIZE, 8, EGL14.EGL_ALPHA_SIZE, 8, EGL14.EGL_NONE,
        )
        assertTrue(EGL14.eglChooseConfig(display, wanted, 0, configs, 0, 1, IntArray(1), 0))
        val context = EGL14.eglCreateContext(display, configs[0], EGL14.EGL_NO_CONTEXT, intArrayOf(EGL14.EGL_CONTEXT_CLIENT_VERSION, 3, EGL14.EGL_NONE), 0)
        val surface = EGL14.eglCreatePbufferSurface(display, configs[0], intArrayOf(EGL14.EGL_WIDTH, 16, EGL14.EGL_HEIGHT, 16, EGL14.EGL_NONE), 0)
        assertTrue(EGL14.eglMakeCurrent(display, surface, surface, context))
        scene = GLES20.glCreateProgram()
        for ((type, source) in listOf(GLES20.GL_VERTEX_SHADER to VERTEX, GLES20.GL_FRAGMENT_SHADER to SCENE)) {
            val s = GLES20.glCreateShader(type)
            GLES20.glShaderSource(s, source)
            GLES20.glCompileShader(s)
            GLES20.glAttachShader(scene, s)
        }
        GLES20.glLinkProgram(scene)
        val ok = IntArray(1).also { GLES20.glGetProgramiv(scene, GLES20.GL_LINK_STATUS, it, 0) }
        assertEquals(GLES20.glGetProgramInfoLog(scene), 1, ok[0])
        gl = GlFrame()
        assertEquals(GLES20.GL_NO_ERROR, GLES20.glGetError())
    }

    @After fun finish() {
        assertEquals("GL error", GLES20.GL_NO_ERROR, GLES20.glGetError())
        gl.release()
    }

    private fun drawScene(to: Image, now: Float, before: Float, jitter: Jitter = Jitter.NONE) {
        GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, to.fbo)
        GLES20.glViewport(0, 0, to.w, to.h)
        GLES20.glEnable(GLES20.GL_DEPTH_TEST)
        GLES20.glDepthFunc(GLES20.GL_ALWAYS)
        GLES20.glUseProgram(scene)
        GLES20.glUniform4f(GLES20.glGetUniformLocation(scene, "uTime"), now, before, jitter.clipX / 2f, jitter.clipY / 2f)
        GLES20.glDrawArrays(GLES20.GL_TRIANGLES, 0, 3)
    }

    /** The exact image: 4x4 samples per pixel, averaged by the downscaler. */
    private fun exact(w: Int, h: Int, now: Float): ByteArray {
        val big = Image(w * 4, h * 4, true)
        val small = Image(w, h, false)
        drawScene(big, now, now)
        gl.downscale(big.color, w * 4, h * 4, w * 4, h * 4, small.fbo, 0, 0, w, h, gammaEncoded = false)
        return small.read()
    }

    private fun psnr(a: ByteArray, b: ByteArray): Double {
        var e = 0.0
        for (i in a.indices) { val d = (a[i].toInt() and 255) - (b[i].toInt() and 255); e += d * d }
        return 10 * log10(65025.0 / (e / a.size + 1e-9))
    }

    @Test fun downscaleIsAnExactAverage() {
        val big = Image(8, 8, false)
        GLES20.glClearColor(1f, 0f, 0f, 1f)
        GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT)
        GLES20.glEnable(GLES20.GL_SCISSOR_TEST)
        GLES20.glScissor(0, 0, 2, 8)
        GLES20.glClearColor(0f, 0f, 1f, 1f)
        GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT)
        GLES20.glDisable(GLES20.GL_SCISSOR_TEST)
        val small = Image(2, 2, false)
        gl.downscale(big.color, 8, 8, 8, 8, small.fbo, 0, 0, 2, 2, gammaEncoded = false)
        val p = small.read()
        assertEquals(127.5, (p[0].toInt() and 255).toDouble(), 1.6)
        assertEquals(255, p[4].toInt() and 255)
    }

    @Test fun spatialUpscalersBeatBilinear() {
        val out = Image(480, 270, false)
        val blended = Image(320, 180, false)
        val want = exact(480, 270, 0f)
        val big = Image(1280, 720, true)
        drawScene(big, 0f, 0f)
        gl.downscale(big.color, 1280, 720, 1280, 720, blended.fbo, 0, 0, 320, 180, gammaEncoded = false)
        GLES20.glBindFramebuffer(GLES30.GL_READ_FRAMEBUFFER, blended.fbo)
        GLES20.glBindFramebuffer(GLES30.GL_DRAW_FRAMEBUFFER, out.fbo)
        GLES30.glBlitFramebuffer(0, 0, 320, 180, 0, 0, 480, 270, GLES20.GL_COLOR_BUFFER_BIT, GLES20.GL_LINEAR)
        val bilinear = psnr(out.read(), want)
        for (method in listOf(Upscaler.FSR1, Upscaler.SGSR1)) {
            gl.upscale(method, blended.color, 320, 180, 320, 180, out.fbo, 0, 0, 480, 270)
            val got = psnr(out.read(), want)
            assertTrue("$method $got dB, bilinear $bilinear dB", got > bilinear + 0.4)
        }
    }

    @Test fun temporalUpscalingAndFrameGeneration() {
        val low = Image(320, 180, true)
        val out = Image(640, 360, false)
        val previous = Image(640, 360, false)
        var result = 0
        var f = FrameInfo(320, 180, 640, 360)
        for (i in 0 until 24) {
            f = FrameInfo(320, 180, 640, 360, Jitter.of(i, 320, 180, 640), reset = i == 0)
            drawScene(low, i * 0.25f, (i - 1) * 0.25f, f.jitter)
            result = gl.temporal(f, null, false, low.color, low.depth, low.motion)
            if (i == 22) gl.sharpen(result, 640, 360, 0f, previous.fbo)
        }
        gl.sharpen(result, 640, 360, 0f, out.fbo)
        val want = exact(640, 360, 23 * 0.25f)
        val upscaled = psnr(out.read(), want)
        val single = Image(640, 360, false)
        GLES20.glBindFramebuffer(GLES30.GL_READ_FRAMEBUFFER, low.fbo)
        GLES20.glBindFramebuffer(GLES30.GL_DRAW_FRAMEBUFFER, single.fbo)
        GLES30.glBlitFramebuffer(0, 0, 320, 180, 0, 0, 640, 360, GLES20.GL_COLOR_BUFFER_BIT, GLES20.GL_LINEAR)
        val bilinear = psnr(single.read(), want)
        assertTrue("temporal $upscaled dB, bilinear $bilinear dB", upscaled > bilinear + 1.5)

        // The image between the last two frames, from the upscaled ones.
        val middle = Image(640, 360, false)
        gl.beginInterpolation(f)
        gl.interpolate(f, 0.5f, previous.color, out.color, low.depth, middle.fbo, 0, 0, 640, 360)
        val half = exact(640, 360, 22.5f * 0.25f)
        val generated = psnr(middle.read(), half)
        val repeated = psnr(previous.read(), half)
        assertTrue("generated $generated dB, repeated $repeated dB", generated > repeated + 1.0)
    }

    private companion object {
        const val VERTEX = "#version 300 es\nout vec2 vUV;\nvoid main() { vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2); vUV = p; gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n"

        /** A tiled floor that scrolls and a disc that moves the other way. Colour, motion (current to previous, UV) and depth. */
        const val SCENE = """#version 300 es
precision highp float;
in vec2 vUV;
layout(location = 0) out vec4 oColor;
layout(location = 1) out vec4 oMotion;
uniform vec4 uTime;
float grid(vec2 p) { vec2 g = abs(fract(p) - 0.5); return step(0.42, max(g.x, g.y)); }
vec2 pan(float t) { return vec2(0.020, 0.008) * t; }
vec2 disc(float t) { return vec2(0.30 + 0.045 * t, 0.55 - 0.02 * t); }
void main() {
    vec2 uv = vUV - uTime.zw;
    vec2 s = (uv - pan(uTime.x)) * vec2(16.0 / 9.0, 1.0);
    vec3 c = mix(vec3(0.25, 0.35, 0.45), vec3(0.75, 0.7, 0.55), 0.5 + 0.5 * sin(s.x * 90.0 + 20.0 * s.y));
    c = mix(c, vec3(0.1, 0.12, 0.15), grid(s * 9.0));
    vec2 m = pan(uTime.y) - pan(uTime.x);
    float z = 0.9;
    vec2 d = (uv - disc(uTime.x)) * vec2(16.0 / 9.0, 1.0);
    if (dot(d, d) < 0.02) { c = mix(vec3(0.85, 0.3, 0.2), vec3(0.95, 0.8, 0.3), grid(d * 22.0)); m = disc(uTime.y) - disc(uTime.x); z = 0.5; }
    oColor = vec4(c, 1.0);
    oMotion = vec4(m, 0.0, 0.0);
    gl_FragDepth = z;
}
"""
    }
}
