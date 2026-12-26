package com.appdimens.games.graphics

import java.io.File
import kotlin.math.abs
import kotlin.math.max
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** Everything graphics.h computes, compared with the C library's own output (native/tools/graphics_golden.c). */
class GraphicsGoldenTest {
    private val json = File("../../native/tests/graphics-golden.json").readText()

    private fun rows(name: String): List<List<Double>> =
        json.substringAfter("\"$name\": [").substringBefore("\n]").trim().lines()
            .map { line -> line.trim().trim(',').removeSurrounding("[", "]").split(',').map { it.toDouble() } }

    private fun same(got: Number, want: Double, what: String) =
        assertTrue("$what: got $got, want $want", abs(got.toDouble() - want) <= 1e-5 * max(1.0, abs(want)))

    @Test fun vendors() {
        val names = Regex("""\["(.*?)",(\d)]""").findAll(json.substringAfter("\"vendors\"").substringBefore("\"ratio\"")).toList()
        assertEquals(10, names.size)
        for (n in names) assertEquals(n.groupValues[1], n.groupValues[2].toInt(), GraphicsDevice.vendorOf(n.groupValues[1]).ordinal)
        assertEquals(GpuVendor.UNKNOWN, GraphicsDevice.vendorOf(null))
    }

    @Test fun ratiosAndMipBias() = rows("ratio").forEach { r ->
        val u = Upscaler.entries[r[0].toInt()]
        val ratio = u.ratio(UpscaleQuality.entries[r[1].toInt()])
        same(ratio, r[2], "$u $r")
        same(u.mipBias((1920f / ratio + 0.5f).toInt(), 1920), r[3], "bias $u $r")
    }

    @Test fun picks() = rows("pick").forEach { r ->
        val d = GraphicsDevice(GpuVendor.entries[r[0].toInt()], GraphicsApi.entries[r[1].toInt()], r[2].toInt(), r[3].toInt(), r[4] != 0.0, r[5] != 0.0)
        assertEquals("$d", r[6].toInt(), d.pickUpscaler().ordinal)
        assertEquals("$d", r[7].toInt(), d.pickFrameGenerator().ordinal)
    }

    @Test fun plans() = rows("plan").forEach { r ->
        val p = FramePlan.of(r[0].toFloat(), r[1].toFloat(), r[2].toInt(), if (r[3] > 0) r[3].toFloat() else 40f, r[4] != 0.0)
        assertEquals("$r", r[5].toInt(), p.multiplier)
        same(p.renderFps, r[6], "$r"); same(p.displayFps, r[7], "$r"); same(p.presentIntervalMs, r[8], "$r"); same(p.addedLatencyMs, r[9], "$r")
    }

    @Test fun jitter() = rows("jitter").forEach { r ->
        val j = Jitter.of(r[0].toInt(), r[1].toInt(), r[2].toInt(), r[3].toInt())
        same(j.px, r[6], "px"); same(j.py, r[7], "py"); same(j.clipX, r[8], "clip x"); same(j.clipY, r[9], "clip y")
        val z = if (r[5] != 0.0) -1f else 1f
        val m = floatArrayOf(1f, 0f, 0f, 0f, 0f, 1.75f, 0f, 0f, 0f, 0f, z, z, 0f, 0f, -0.25f, 0f)
        j.applyTo(GraphicsApi.entries[r[4].toInt()], m)
        for (k in 0..15) assertEquals("matrix $k $r", r[10 + k], m[k].toDouble(), 1e-7)
    }

    @Test fun governor() {
        val g = FrameGovernor(120f, 60f)
        for (r in rows("governor")) {
            if (r[2] >= 0) g.updateThermal(r[2].toFloat())
            repeat(r[0].toInt()) { g.update(r[1].toFloat() * g.scale * g.scale) }
            same(g.scale, r[3], "scale $r"); same(g.fps, r[4], "fps $r")
        }
        val before = g.thermal
        g.updateThermal(Float.NaN)
        assertEquals(before, g.thermal, 0f)
        assertEquals(PixelSize(1, 1), FrameGovernor(60f, 60f).renderSize(0, 0))
    }

    @Test fun shaderParameters() = rows("params").forEach { r ->
        val api = GraphicsApi.entries[r[0].toInt()]
        val i = r[4].toInt()
        val cur = floatArrayOf(1f, 0f, 0f, 0f, 0f, 1.75f, 0f, 0f, 0f, 0f, -1.002f, -1f, 0f, 0f, -0.2f, 0f)
        val prev = cur.copyOf().also { it[12] = 0.05f; it[8] = 0.01f }
        val f = FrameInfo(854, 480, r[5].toInt(), r[6].toInt(), Jitter.of(i, 854, 480, r[5].toInt()), 0.5f, -0.5f, reverseZ = i >= 8, reset = i == 3)
        val t = ShaderParams.temporal(f, api, if (r[1] != 0.0) ShaderParams.reprojection(api, cur, prev, i >= 8) else null, r[2] != 0.0)
        for (k in 0..31) same(t[k], r[7 + k], "temporal $i $k")
        val n = ShaderParams.interpolate(f, api, r[3].toFloat())
        for (k in 0..7) same(n[k], r[39 + k], "interpolate $i $k")
        assertNull(ShaderParams.inverse(FloatArray(16)))
    }

    @Test fun pacing() {
        assertEquals(40f, FramePlan.pacedFps(120f, 47f), 1e-3f)
        assertEquals(16_666_667.0, FramePlan.of(60f, 120f, 2).presentTimeNs(0, 2).toDouble(), 10.0)
        assertTrue(FramePlan.shouldSkipGeneration(cameraCut = false, sizeChanged = false, frameMs = 60f, expectedMs = 16f))
    }
}
