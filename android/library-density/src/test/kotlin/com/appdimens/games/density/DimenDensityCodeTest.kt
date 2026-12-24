package com.appdimens.games.density

import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * [EN] Density code-side extensions return **px** (family convention).
 * [PT] As extensões code de Density retornam **px** (convenção da família).
 */
class DimenDensityCodeTest {

    @After fun tearDown() = GameScreen.update(GameMetrics.DEFAULT)

    private fun publish(w: Int, h: Int, fullscreen: Boolean = true): GameMetrics =
        GameMetrics.of(w, h, densityDpi = 440, isFullscreen = fullscreen) // density 2.75
            .also { GameScreen.update(it) }

    private fun dp(m: GameMetrics, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float =
        GameMath.calculateDensityDp(48f, m, applyAspectRatio = ar, qualifier = q)

    @Test fun live_variants_return_px() {
        val m = publish(360, 800)
        assertEquals(dp(m) * 2.75f, 48f.dsdp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f, 48f.dsdpa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f, 48f.dhdp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f, 48f.dwdp(null), 1e-3f)
        assertEquals(48f.dsdp(null), 48.dsdp(null), 0f)
    }

    @Test fun px_names_are_synonyms() {
        publish(800, 360)
        assertEquals(48f.dsdp(null), 48f.dsdpPx(null), 0f)
        assertEquals(48f.dhdp(null), 48f.dhdpPx(null), 0f)
        assertEquals(48f.dwdp(null), 48f.dwdpPx(null), 0f)
        assertEquals(48.dsdp(null), 48.dsdpPx(null), 0f)
    }

    @Test fun invariant_variants_return_px_of_the_fullscreen_reference() {
        val anchor = publish(360, 800)
        publish(300, 500, fullscreen = false)
        assertEquals(dp(anchor) * 2.75f, 48f.dsdpi(null), 1e-3f)
        assertEquals(dp(anchor, ar = true) * 2.75f, 48f.dsdpia(null), 1e-3f)
    }

    @Test fun text_is_the_same_curve_times_font_scale() {
        val m = GameMetrics.of(360, 800, densityDpi = 440, fontScale = 1.3f)
        GameScreen.update(m)
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.dssp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.dsspa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f * 1.3f, 48f.dhsp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f * 1.3f, 48f.dwsp(null), 1e-3f)
        assertEquals(48f.dssp(null), 48.dssp(null), 0f)
        GameScreen.update(GameMetrics.of(300, 500, densityDpi = 440, fontScale = 1.3f, isFullscreen = false))
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.dsspi(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.dsspia(null), 1e-3f)
    }
}
