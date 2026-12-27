package com.appdimens.games.graphics

import android.content.Context
import android.opengl.GLES20
import android.opengl.GLES30
import android.os.Build
import android.os.PowerManager
import android.os.SystemClock

/**
 * Reads the thermal headroom (Android 11 and later) for [FrameGovernor.updateThermal], no more often than the platform
 * allows: it answers NaN when asked more than once every 10 seconds. Call [poll] every frame.
 */
public class ThermalMonitor(context: Context) {
    private val power = context.applicationContext.getSystemService(Context.POWER_SERVICE) as? PowerManager
    private var next = 0L

    /** A new value when one was due, NaN otherwise. */
    public fun poll(): Float {
        val now = SystemClock.elapsedRealtime()
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R || power == null || now < next) return Float.NaN
        next = now + 10_500
        return power.getThermalHeadroom(10)
    }
}

/**
 * GPU time of the frame, through EXT_disjoint_timer_query. Results arrive a few frames later, without stalling.
 * Create and use it on the GL thread. When [isSupported] is false (some phones), [end] returns NaN, and the frame time
 * of a renderer that is not limited by vsync is the best substitute.
 */
public class GpuTimer {
    public val isSupported: Boolean = GLES20.glGetString(GLES20.GL_EXTENSIONS).orEmpty().contains("GL_EXT_disjoint_timer_query")
    private val queries = IntArray(RING)
    private val pending = BooleanArray(RING)
    private val out = IntArray(1)
    private var index = 0
    private var open = false

    init { if (isSupported) GLES30.glGenQueries(RING, queries, 0) }

    public fun begin() {
        if (!isSupported || pending[index]) return
        GLES30.glBeginQuery(TIME_ELAPSED_EXT, queries[index])
        open = true
    }

    /** Ends the measurement and returns the newest result that is ready, in milliseconds, or NaN. */
    public fun end(): Float {
        if (!isSupported) return Float.NaN
        if (open) {
            GLES30.glEndQuery(TIME_ELAPSED_EXT)
            pending[index] = true
            open = false
        }
        index = (index + 1) % RING
        var ms = Float.NaN
        for (k in 0 until RING) {
            val i = (index + k) % RING
            if (!pending[i]) continue
            GLES30.glGetQueryObjectuiv(queries[i], GLES30.GL_QUERY_RESULT_AVAILABLE, out, 0)
            if (out[0] == 0) break
            GLES30.glGetQueryObjectuiv(queries[i], GLES30.GL_QUERY_RESULT, out, 0)
            pending[i] = false
            ms = (out[0].toLong() and 0xFFFFFFFFL) / 1e6f
        }
        // The clock of the GPU jumped (frequency change, another app): the values are not valid.
        GLES20.glGetIntegerv(GPU_DISJOINT_EXT, out, 0)
        return if (out[0] != 0) Float.NaN else ms
    }

    private companion object {
        const val RING = 5
        const val TIME_ELAPSED_EXT = 0x88BF
        const val GPU_DISJOINT_EXT = 0x8FBB
    }
}
