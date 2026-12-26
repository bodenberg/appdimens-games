package com.example.appdimens.games.sample

import android.app.Activity
import android.os.Bundle
import android.view.Choreographer
import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import com.appdimens.games.core.GameScreen
import com.appdimens.games.jni.NativeBridge

/**
 * [EN] The surface side of a Vulkan or custom C++ renderer, without the renderer: it publishes the metrics on every
 * `surfaceChanged`, runs the native kernels from the frame callback and fills the surface with a colour. A real engine puts
 * its swapchain here; `adg_native_viewport()` of `appdimens/graphics.h` has the memory layout of `VkViewport`.
 *
 * [PT] O lado da superfície de um renderizador Vulkan ou C++, sem o renderizador: publica as métricas a cada
 * `surfaceChanged`, chama os kernels nativos no callback de quadro e pinta a superfície. Um motor real cria a swapchain aqui;
 * `adg_native_viewport()`, de `appdimens/graphics.h`, tem o mesmo layout de memória de `VkViewport`.
 */
class SurfaceGameActivity : Activity(), SurfaceHolder.Callback2, Choreographer.FrameCallback {

    private lateinit var surfaceView: SurfaceView
    private var running = false
    private var fpsFrames = 0
    private var fpsWindowStart = 0L

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        surfaceView = SurfaceView(this)
        surfaceView.holder.addCallback(this)
        setContentView(surfaceView)
    }

    override fun onResume() {
        super.onResume()
        running = true
        Choreographer.getInstance().postFrameCallback(this)
    }

    override fun onPause() {
        running = false
        Choreographer.getInstance().removeFrameCallback(this)
        super.onPause()
    }

    // ─── Surface lifecycle → auto-adjust hooks ──────────────────────────────

    override fun surfaceCreated(holder: SurfaceHolder) {
        GameScreen.updateFromContext(this, fullscreen = true)
        publishNativeMetrics()
    }

    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
        // THE resize story: new snapshot published; all kernels adjust on the next frame.
        GameScreen.updateFromContext(this, fullscreen = true)
        publishNativeMetrics()
    }

    /** Mirrors the live snapshot into the C++ hub so JNI kernels stay in sync. */
    private fun publishNativeMetrics() {
        if (!NativeBridge.isAvailable) return
        val cfg = resources.configuration
        NativeBridge.updateMetrics(
            widthDp = cfg.screenWidthDp.toFloat(),
            heightDp = cfg.screenHeightDp.toFloat(),
            smallestWidthDp = cfg.smallestScreenWidthDp.toFloat(),
            densityDpi = cfg.densityDpi.toFloat(),
            fontScale = cfg.fontScale,
            fullscreen = true
        )
    }

    override fun surfaceDestroyed(holder: SurfaceHolder) { /* demo */ }

    override fun surfaceRedrawNeeded(holder: SurfaceHolder) { /* demo */ }

    // ─── Frame loop ─────────────────────────────────────────────────────────

    override fun doFrame(frameTimeNanos: Long) {
        if (!running) return
        val m = GameScreen.metrics()

        // Animated clear color driven by the BALANCED factor (visual proof of scaling).
        val factor = m.scale
        val t = frameTimeNanos / 1_000_000_000f
        val r = 0.5f + 0.5f * kotlin.math.sin(t * 1.1f * factor)
        val g = 0.5f + 0.5f * kotlin.math.sin(t * 0.9f * factor + 2.1f)

        drawClearColor(surfaceView.holder.surface, r, g, 0.12f)

        fpsFrames++
        if (fpsWindowStart == 0L) fpsWindowStart = frameTimeNanos
        if (frameTimeNanos - fpsWindowStart >= 1_000_000_000L) {
            // Exercise the JNI kernel path too (same math, native hub).
            val nativePx = if (NativeBridge.isAvailable) NativeBridge.scaled(48f) else 0f
            title = "Surface · ${fpsFrames} FPS · scale=${"%.2f".format(factor)}" +
                if (nativePx > 0f) " · native48=${"%.1f".format(nativePx)}px" else " · native off"
            fpsFrames = 0; fpsWindowStart = frameTimeNanos
        }
        Choreographer.getInstance().postFrameCallback(this)
    }

    /** Locks the canvas and fills it (swapchain-clear equivalent for the demo). */
    private fun drawClearColor(surface: Surface?, r: Float, g: Float, b: Float): Boolean {
        if (surface == null || !surface.isValid) return false
        return try {
            val canvas = surface.lockHardwareCanvas() ?: return false
            canvas.drawColor(android.graphics.Color.rgb((r * 255).toInt(), (g * 255).toInt(), (b * 255).toInt()))
            surface.unlockCanvasAndPost(canvas)
            true
        } catch (_: Exception) { false }
    }
}
