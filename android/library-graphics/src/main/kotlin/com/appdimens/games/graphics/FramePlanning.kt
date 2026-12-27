package com.appdimens.games.graphics

import kotlin.math.abs
import kotlin.math.floor
import kotlin.math.ln
import kotlin.math.max
import kotlin.math.min
import kotlin.math.pow
import kotlin.math.sqrt
import kotlin.math.tan

// Port of native/include/appdimens/{games,graphics}.h: same order of the enums, same results (GraphicsGoldenTest).

public enum class GpuVendor { UNKNOWN, AMD, NVIDIA, INTEL, QUALCOMM, ARM, APPLE, IMAGINATION, SAMSUNG }

public enum class GraphicsApi { OPENGL, OPENGL_ES, WEBGL, VULKAN, D3D11, D3D12, METAL, WEBGPU }

public enum class Upscaler {
    NONE, FSR1, FSR2, FSR3, DLSS, XESS, METALFX, TSR, PSSR, SGSR1, SGSR2, ARM_ASR, ARM_NSS, ADRENO_NEURAL_FUSION;

    public val bit: Int get() = 1 shl ordinal

    /** True for upscalers that keep a history and need jitter, depth and motion vectors. */
    public val isTemporal: Boolean get() = this != NONE && this != FSR1 && this != SGSR1

    /** Whether the technique can exist for this API at all. It does not replace the vendor's own runtime check. */
    public fun supports(api: GraphicsApi): Boolean = when (this) {
        FSR2, FSR3 -> api == GraphicsApi.D3D12 || api == GraphicsApi.VULKAN
        DLSS, XESS -> api == GraphicsApi.D3D11 || api == GraphicsApi.D3D12 || api == GraphicsApi.VULKAN
        METALFX -> api == GraphicsApi.METAL
        ARM_ASR -> api == GraphicsApi.VULKAN || api == GraphicsApi.OPENGL_ES
        ARM_NSS, ADRENO_NEURAL_FUSION -> api == GraphicsApi.VULKAN
        else -> true
    }

    /** Display size ÷ render size per axis. A preset the technique does not have falls back to the nearest one. */
    public fun ratio(quality: UpscaleQuality): Float {
        val row = RATIOS[ordinal]
        for (d in row.indices) {
            row.getOrNull(quality.ordinal - d)?.takeIf { it > 0f }?.let { return it }
            row.getOrNull(quality.ordinal + d)?.takeIf { it > 0f }?.let { return it }
        }
        return 1f
    }

    /** Bias to add to the texture LOD: log2(render ÷ display), minus 1 for temporal upscalers other than XeSS. */
    public fun mipBias(renderWidth: Int, displayWidth: Int): Float {
        if (this == NONE || renderWidth <= 0 || renderWidth >= displayWidth) return 0f
        val b = (ln(renderWidth.toDouble() / displayWidth) / ln(2.0)).toFloat()
        return if (isTemporal && this != XESS) b - 1f else b
    }

    private companion object {
        val SPATIAL = floatArrayOf(0f, 0f, 1.3f, 1.5f, 1.7f, 2f, 0f)
        val FSR = floatArrayOf(1f, 0f, 0f, 1.5f, 1.7f, 2f, 3f)
        val PHONE = floatArrayOf(1f, 0f, 0f, 1.5f, 1.7f, 2f, 0f)
        val RATIOS = arrayOf(
            FloatArray(7) { 1f }, SPATIAL, FSR, FSR, floatArrayOf(1f, 0f, 0f, 1.5f, 1.7241379f, 2f, 3f),
            floatArrayOf(1f, 1.3f, 1.5f, 1.7f, 2f, 2.3f, 3f), floatArrayOf(1f, 0f, 1.3f, 1.5f, 1.7f, 2f, 3f), FSR, FSR,
            floatArrayOf(1f, 0f, 1.3f, 1.5f, 1.7f, 2f, 0f), PHONE, PHONE,
            floatArrayOf(0f, 0f, 0f, 1.5f, 0f, 2f, 0f), floatArrayOf(0f, 0f, 0f, 0f, 0f, 2f, 0f),
        )
    }
}

public enum class UpscaleQuality { NATIVE_AA, ULTRA_QUALITY_PLUS, ULTRA_QUALITY, QUALITY, BALANCED, PERFORMANCE, ULTRA_PERFORMANCE }

/** [BUILT_IN] is `interpolate.frag`, which [GlFrame] runs on any OpenGL ES 3.0 phone. */
public enum class FrameGenerator(public val maxMultiplier: Int) {
    NONE(1), FSR(2), DLSS(6), XESS(4), METALFX(2), ADRENO_NEURAL_FUSION(2), ARM_NFRU(2), BUILT_IN(4);

    public val bit: Int get() = 1 shl ordinal

    public fun supports(api: GraphicsApi): Boolean = when (this) {
        NONE, BUILT_IN -> true
        FSR, DLSS -> api == GraphicsApi.D3D12 || api == GraphicsApi.VULKAN
        XESS -> api == GraphicsApi.D3D12
        METALFX -> api == GraphicsApi.METAL
        ADRENO_NEURAL_FUSION, ARM_NFRU -> api == GraphicsApi.VULKAN
    }
}

public data class PixelSize(val width: Int, val height: Int)

/** Sub-pixel jitter: [px], [py] in render pixels (+Y down), [clipX], [clipY] the same offset in NDC with +Y up. */
public data class Jitter(val px: Float, val py: Float, val clipX: Float, val clipY: Float) {
    /** Moves the image of a column-major projection matrix by this jitter: translate(clipX, clipY) × projection. */
    public fun applyTo(api: GraphicsApi, projection: FloatArray) {
        val ty = if (api == GraphicsApi.VULKAN) -clipY else clipY
        for (c in 0..3) {
            projection[c * 4] += clipX * projection[c * 4 + 3]
            projection[c * 4 + 1] += ty * projection[c * 4 + 3]
        }
    }

    public companion object {
        public val NONE: Jitter = Jitter(0f, 0f, 0f, 0f)

        /** Halton (2, 3) sequence whose length grows with the upscaling ratio, as FSR, DLSS and XeSS ask. */
        public fun of(frame: Int, renderWidth: Int, renderHeight: Int, displayWidth: Int): Jitter {
            val r = if (renderWidth > 0) displayWidth.toFloat() / renderWidth else 1f
            val i = Math.floorMod(frame, max(1, (8f * r * r).toInt())) + 1
            val x = halton(i, 2) - 0.5f
            val y = halton(i, 3) - 0.5f
            return Jitter(x, y, 2f * x / max(renderWidth, 1), -2f * y / max(renderHeight, 1))
        }

        private fun halton(index: Int, base: Int): Float {
            var i = index
            var f = 1f
            var r = 0f
            while (i > 0) { f /= base; r += f * (i % base); i /= base }
            return r
        }
    }
}

/**
 * What the game ships and this phone can run.
 *
 * @param upscalers sum of [Upscaler.bit] of each technique the game includes AND whose runtime check passed.
 * @param frameGenerators the same for [FrameGenerator.bit].
 * @param motionVectors the renderer writes motion vectors and depth; everything temporal needs them.
 */
public data class GraphicsDevice(
    val vendor: GpuVendor,
    val api: GraphicsApi,
    val upscalers: Int = Upscaler.FSR1.bit or Upscaler.SGSR1.bit or Upscaler.SGSR2.bit,
    val frameGenerators: Int = FrameGenerator.BUILT_IN.bit,
    val motionVectors: Boolean = true,
    val lowPower: Boolean = true,
) {
    /** The GPU maker's own first, then cross-vendor temporal ones, then spatial. */
    public fun pickUpscaler(): Upscaler {
        val own = when (vendor) {
            GpuVendor.AMD -> listOf(Upscaler.FSR3, Upscaler.FSR2)
            GpuVendor.NVIDIA -> listOf(Upscaler.DLSS)
            GpuVendor.INTEL -> listOf(Upscaler.XESS)
            GpuVendor.QUALCOMM -> listOf(Upscaler.ADRENO_NEURAL_FUSION, Upscaler.SGSR2)
            GpuVendor.ARM -> listOf(Upscaler.ARM_NSS, Upscaler.ARM_ASR)
            GpuVendor.APPLE -> listOf(Upscaler.METALFX)
            GpuVendor.IMAGINATION, GpuVendor.SAMSUNG -> listOf(Upscaler.ARM_ASR, Upscaler.SGSR2)
            GpuVendor.UNKNOWN -> emptyList()
        }
        return (own + if (lowPower) MOBILE else DESKTOP).firstOrNull {
            upscalers and it.bit != 0 && it.supports(api) && (motionVectors || !it.isTemporal)
        } ?: Upscaler.NONE
    }

    public fun pickFrameGenerator(): FrameGenerator {
        if (!motionVectors) return FrameGenerator.NONE
        val own = when (vendor) {
            GpuVendor.NVIDIA -> FrameGenerator.DLSS
            GpuVendor.APPLE -> FrameGenerator.METALFX
            GpuVendor.QUALCOMM -> FrameGenerator.ADRENO_NEURAL_FUSION
            GpuVendor.ARM -> FrameGenerator.ARM_NFRU
            GpuVendor.INTEL -> FrameGenerator.XESS
            else -> FrameGenerator.FSR
        }
        return listOf(own, FrameGenerator.FSR, FrameGenerator.XESS, FrameGenerator.BUILT_IN)
            .firstOrNull { frameGenerators and it.bit != 0 && it.supports(api) } ?: FrameGenerator.NONE
    }

    public companion object {
        private val DESKTOP = listOf(
            Upscaler.PSSR, Upscaler.FSR3, Upscaler.XESS, Upscaler.TSR, Upscaler.FSR2, Upscaler.ARM_ASR, Upscaler.SGSR2, Upscaler.FSR1, Upscaler.SGSR1,
        )
        private val MOBILE = listOf(
            Upscaler.ARM_ASR, Upscaler.SGSR2, Upscaler.FSR3, Upscaler.FSR2, Upscaler.XESS, Upscaler.TSR, Upscaler.SGSR1, Upscaler.FSR1,
        )

        /** From `glGetString(GL_RENDERER)` or `VkPhysicalDeviceProperties.deviceName`. */
        public fun vendorOf(gpuName: String?): GpuVendor {
            fun has(vararg words: String) = gpuName != null && words.any { gpuName.contains(it, ignoreCase = true) }
            return when {
                has("adreno", "qualcomm") -> GpuVendor.QUALCOMM
                has("xclipse", "samsung") -> GpuVendor.SAMSUNG
                has("mali", "immortalis") -> GpuVendor.ARM
                has("powervr", "imagination") -> GpuVendor.IMAGINATION
                has("nvidia", "geforce", "tegra") -> GpuVendor.NVIDIA
                has("intel") -> GpuVendor.INTEL
                has("radeon", "amd ") -> GpuVendor.AMD
                has("apple") -> GpuVendor.APPLE
                else -> GpuVendor.UNKNOWN
            }
        }
    }
}

/**
 * How to run frame generation: render at [renderFps] and show [multiplier] images per rendered frame.
 * [addedLatencyMs] is how much later the newest rendered frame appears, because it waits for the generated ones.
 */
public data class FramePlan(val multiplier: Int, val renderFps: Float) {
    val displayFps: Float get() = renderFps * multiplier
    val presentIntervalMs: Float get() = if (displayFps > 0f) 1000f / displayFps else 0f
    val addedLatencyMs: Float get() = presentIntervalMs * (multiplier - 1)

    /** Position in time of generated image [k] (1 … multiplier-1): 0 = previous rendered frame, 1 = current one. */
    public fun phase(k: Int): Float = k.toFloat() / multiplier

    /** When to present image [k]; the rendered one is `k = multiplier`. For `EGLExt.eglPresentationTimeANDROID`. */
    public fun presentTimeNs(anchorNs: Long, k: Int): Long = anchorNs + (presentIntervalMs.toDouble() * 1e6 * k + 0.5).toLong()

    public companion object {
        /**
         * @param renderFps what the game sustains WITH the generator running.
         * @param minRenderFps lowest base rate accepted. Below about 40 the artefacts and the delay cost more than the
         *   smoothness gives, so 40 is the default.
         * @param variableRefresh the display follows the game (no fixed refresh).
         */
        public fun of(
            renderFps: Float, refreshHz: Float, maxMultiplier: Int, minRenderFps: Float = 40f, variableRefresh: Boolean = false,
        ): FramePlan {
            val fps = if (renderFps > 0f) renderFps else 0f
            val hz = if (refreshHz > 0f) refreshHz else fps
            var plan = FramePlan(1, if (variableRefresh) min(fps, hz) else pacedFps(hz, fps, 1f))
            for (m in 2..maxMultiplier) {
                var r = min(fps, hz / m)
                if (!variableRefresh) r = pacedFps(hz, r * m, 1f) / m
                if (r >= minRenderFps - 0.01f && r * m > plan.displayFps * 1.01f) plan = FramePlan(m, r)
            }
            return plan
        }

        /** Highest rate up to [achievableFps] that divides the refresh rate evenly (120 Hz: 120, 60, 40, 30). */
        public fun pacedFps(refreshHz: Float, achievableFps: Float, minFps: Float = 30f): Float {
            if (!(refreshHz > 0f)) return if (achievableFps > 0f) achievableFps else 0f
            var best = refreshHz
            for (n in 1..240) {
                val f = refreshHz / n
                if (n > 1 && f < minFps - 0.01f) break
                best = f
                if (f <= achievableFps * 1.005f) break
            }
            return best
        }

        /** True after a camera cut, a resize or a hitch: show the rendered frame and reset the history. */
        public fun shouldSkipGeneration(cameraCut: Boolean, sizeChanged: Boolean, frameMs: Float, expectedMs: Float): Boolean =
            cameraCut || sizeChanged || (expectedMs > 0f && frameMs > expectedMs * 2.5f)
    }
}

/**
 * GPU time and temperature → render scale and frame rate. Resolution reacts first; the rate goes down one even step of
 * the refresh rate only when the lowest scale has not been enough for 30 frames, and returns after 240 with room to spare.
 */
public class FrameGovernor(
    refreshHz: Float, targetFps: Float, minFps: Float = 30f, private val minScale: Float = 0.5f, private val maxScale: Float = 1f,
) {
    private val refresh = if (refreshHz > 0f) refreshHz else 60f
    private val lowest = if (minFps > 0f) minFps else 30f
    private val target = FramePlan.pacedFps(refresh, if (targetFps > 0f) targetFps else refresh, lowest)
    private var average = 0f
    private var starving = 0
    private var comfortable = 0

    /** Rate to run at now. */
    public var fps: Float = target
        private set

    /** Per-axis render scale. */
    public var scale: Float = maxScale
        private set

    /** Last valid headroom: 0 = cool, 1 = the phone throttles. */
    public var thermal: Float = 0f
        private set

    /** Share of the frame budget in use: 1 = all, lower while the phone is hot. */
    public var relief: Float = 1f
        private set

    /** Render size for a display size, at the current [scale] on top of an upscaler's own [ratio]. */
    public fun renderSize(displayWidth: Int, displayHeight: Int, ratio: Float = 1f): PixelSize =
        PixelSize(max(1, (displayWidth * scale / ratio + 0.5f).toInt()), max(1, (displayHeight * scale / ratio + 0.5f).toInt()))

    /** Feed it from [ThermalMonitor]. NaN is ignored. */
    public fun updateThermal(headroom: Float) {
        if (!(headroom >= 0f && headroom < 100f)) return
        thermal = headroom
        relief = if (headroom < 0.85f) 1f else if (headroom < 1f) 1f - (headroom - 0.85f) * 2f else 0.7f
    }

    /** Feeds the GPU time of the last rendered frame (see [GpuTimer]) and returns [scale]. */
    public fun update(gpuMs: Float): Float {
        if (thermal >= 1f && fps >= target * 0.995f) changeRate(nextRate(up = false))
        val budget = 1000f / fps * relief
        if (gpuMs > 0f && gpuMs < 1e6f) {
            average = if (average > 0f) average + SMOOTHING * (gpuMs - average) else gpuMs
            var want = scale * sqrt(budget * HEADROOM / average)
            if (want > scale) want = scale + (want - scale) * 0.25f
            val q = floor(want.coerceIn(minScale, maxScale) / STEP + 0.5f) * STEP
            if (abs(q - scale) > STEP * 0.5f) scale = q
            scale = scale.coerceIn(minScale, maxScale)
        }
        if (average <= 0f) return scale
        if (scale <= minScale + STEP * 0.5f && average > budget) {
            comfortable = 0
            if (++starving >= 30) changeRate(nextRate(up = false))
        } else {
            val up = nextRate(up = true)
            val s = (minScale + (maxScale - minScale) * 0.25f) / scale
            starving = 0
            if (up > fps && thermal < 0.85f && average * s * s < 1000f / up * HEADROOM) {
                if (++comfortable >= 240) changeRate(up)
            } else {
                comfortable = 0
            }
        }
        return scale
    }

    private fun changeRate(value: Float) { fps = value; starving = 0; comfortable = 0 }

    private fun nextRate(up: Boolean): Float {
        var last = refresh
        for (n in 1..240) {
            val f = refresh / n
            if (f < lowest - 0.01f) break
            if (up) {
                if (f <= fps * 1.005f) return if (last <= target * 1.005f) last else fps
                last = f
            } else if (f < fps * 0.995f) return f
        }
        return fps
    }

    private companion object {
        const val SMOOTHING = 0.2f
        const val HEADROOM = 0.92f
        const val STEP = 1f / 64f
    }
}

/**
 * One rendered frame, as every technique needs to know it.
 *
 * @param motionToUvX multiply the values of the motion texture by this to get UV units (0 … 1 across the image) that lead
 *   from the current to the previous position. With OpenGL texture units use 1 for X and -1 for Y, because Y is +down here.
 */
public class FrameInfo(
    public val renderWidth: Int, public val renderHeight: Int, public val displayWidth: Int, public val displayHeight: Int,
    public var jitter: Jitter = Jitter.NONE,
    public var motionToUvX: Float = 1f, public var motionToUvY: Float = -1f,
    public var verticalFovRad: Float = 1.0471976f,
    public var reverseZ: Boolean = false, public var hdr: Boolean = false, public var reset: Boolean = false,
)

/** The 8 vec4 of the shaders (`uParam`, or Vulkan push constants) as 32 floats, and the matrices they need. */
public object ShaderParams {
    private fun textureY(api: GraphicsApi) = if (api <= GraphicsApi.WEBGL) -1f else 1f

    private fun params(vararg rows: Float): FloatArray = rows.copyOf(32)

    /** `fsr1_easu`, `sgsr1`, `downscale`. The image sits at the origin of a texture that may be larger. */
    public fun spatial(renderW: Int, renderH: Int, texW: Int, texH: Int, outW: Int, outH: Int, gammaEncoded: Boolean = false): FloatArray =
        params(renderW.toFloat(), renderH.toFloat(), texW.toFloat(), texH.toFloat(), outW.toFloat(), outH.toFloat(), if (gammaEncoded) 1f else 0f)

    /** `fsr1_rcas`: 1 is the strongest sharpening, 0 the weakest. */
    public fun sharpen(w: Int, h: Int, sharpness: Float): FloatArray =
        params(w.toFloat(), h.toFloat(), 2f.pow(-2f * (1f - if (sharpness > 0f) min(sharpness, 1f) else 0f)))

    /** `sgsr2_convert` and `sgsr2_upscale`. [reproject] null: the motion texture includes the camera everywhere. */
    public fun temporal(f: FrameInfo, api: GraphicsApi, reproject: FloatArray?, still: Boolean): FloatArray {
        val p = FloatArray(32)
        val ys = textureY(api)
        val scale = f.displayWidth.toFloat() / max(f.renderWidth, 1)
        val area = scale * f.displayHeight / max(f.renderHeight, 1)
        for (i in 0..15) p[i] = reproject?.get(i) ?: if (i % 5 == 0) 1f else 0f
        p[16] = f.renderWidth.toFloat(); p[17] = f.renderHeight.toFloat(); p[18] = f.displayWidth.toFloat(); p[19] = f.displayHeight.toFloat()
        p[20] = f.jitter.px; p[21] = f.jitter.py * ys; p[22] = min(scale, 1.99f); p[23] = if (area < 2.714f) area * area * area else 20f
        p[24] = tan(f.verticalFovRad * 0.5f) * f.renderWidth / max(f.renderHeight, 1)
        p[25] = if (still) 0.3f else 0f; p[26] = if (f.reset) 1f else 0f; p[27] = if (f.reverseZ) 1f else 0f
        p[28] = f.motionToUvX; p[29] = f.motionToUvY * ys; p[30] = if (reproject != null) 1f else 0f
        return p
    }

    /** `motion_tiles` and `interpolate`; the first ignores [phase]. */
    public fun interpolate(f: FrameInfo, api: GraphicsApi, phase: Float): FloatArray = params(
        f.renderWidth.toFloat(), f.renderHeight.toFloat(), f.motionToUvX, f.motionToUvY * textureY(api),
        f.displayWidth.toFloat(), f.displayHeight.toFloat(), phase, if (f.reverseZ) 1f else 0f,
    )

    /** out = a × b, column-major. */
    public fun multiply(a: FloatArray, b: FloatArray): FloatArray = FloatArray(16) { i ->
        var s = 0f
        for (k in 0..3) s += a[k * 4 + i % 4] * b[i / 4 * 4 + k]
        s
    }

    /** Inverse of a column-major 4×4 matrix, or null. (Doubles: `android.opengl.Matrix.invertM` loses depth precision.) */
    public fun inverse(m: FloatArray): FloatArray? {
        val a = Array(4) { r -> DoubleArray(8) { c -> if (c < 4) m[c * 4 + r].toDouble() else if (c - 4 == r) 1.0 else 0.0 } }
        for (c in 0..3) {
            val best = (c..3).maxByOrNull { abs(a[it][c]) }!!
            if (!(abs(a[best][c]) > 1e-30)) return null
            a[c] = a[best].also { a[best] = a[c] }
            val inv = 1.0 / a[c][c]
            for (k in 0..7) a[c][k] *= inv
            for (r in 0..3) if (r != c) {
                val f = a[r][c]
                for (k in 0..7) a[r][k] -= f * a[c][k]
            }
        }
        return FloatArray(16) { i -> a[i % 4][i / 4 + 4].toFloat() }
    }

    /**
     * Takes (u, v, depth, 1) of this frame to homogeneous (u, v) of the previous one, from the two view-projection matrices
     * WITHOUT jitter. [flipY]: Vulkan with a negative viewport height. Null when the matrix has no inverse.
     */
    public fun reprojection(api: GraphicsApi, viewProj: FloatArray, prevViewProj: FloatArray, flipY: Boolean = false): FloatArray? {
        val gl = api <= GraphicsApi.WEBGL
        val ys = if (gl || (api == GraphicsApi.VULKAN && !flipY)) 1f else -1f
        val inv = inverse(viewProj) ?: return null
        val toNdc = floatArrayOf(2f, 0f, 0f, 0f, 0f, 2f * ys, 0f, 0f, 0f, 0f, if (gl) 2f else 1f, 0f, -1f, -ys, if (gl) -1f else 0f, 1f)
        val toUv = floatArrayOf(0.5f, 0f, 0f, 0f, 0f, 0.5f * ys, 0f, 0f, 0f, 0f, 1f, 0f, 0.5f, 0.5f, 0f, 1f)
        return multiply(toUv, multiply(prevViewProj, multiply(inv, toNdc)))
    }
}
