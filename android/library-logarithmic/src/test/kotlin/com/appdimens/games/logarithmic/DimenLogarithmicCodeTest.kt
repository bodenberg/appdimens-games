package com.appdimens.games.logarithmic

import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * [EN] Logarithmic code-side extensions return **px** (family convention).
 * [PT] As extensões code de Logarithmic retornam **px** (convenção da família).
 */
class DimenLogarithmicCodeTest {

    @After fun tearDown() = GameScreen.update(GameMetrics.DEFAULT)

    private fun publish(w: Int, h: Int, fullscreen: Boolean = true): GameMetrics =
        GameMetrics.of(w, h, densityDpi = 440, isFullscreen = fullscreen) // density 2.75
            .also { GameScreen.update(it) }

    private fun dp(m: GameMetrics, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float =
        GameMath.calculateLogarithmicDp(48f, m, applyAspectRatio = ar, qualifier = q)

    @Test fun live_variants_return_px() {
        val m = publish(360, 800)
        assertEquals(dp(m) * 2.75f, 48f.logsdp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f, 48f.logsdpa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f, 48f.loghdp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f, 48f.logwdp(null), 1e-3f)
        assertEquals(48f.logsdp(null), 48.logsdp(null), 0f)
    }

    @Test fun px_names_are_synonyms() {
        publish(800, 360)
        assertEquals(48f.logsdp(null), 48f.logsdpPx(null), 0f)
        assertEquals(48f.loghdp(null), 48f.loghdpPx(null), 0f)
        assertEquals(48f.logwdp(null), 48f.logwdpPx(null), 0f)
        assertEquals(48.logsdp(null), 48.logsdpPx(null), 0f)
    }

    @Test fun invariant_variants_return_px_of_the_fullscreen_reference() {
        val anchor = publish(360, 800)
        publish(300, 500, fullscreen = false)
        assertEquals(dp(anchor) * 2.75f, 48f.logsdpi(null), 1e-3f)
        assertEquals(dp(anchor, ar = true) * 2.75f, 48f.logsdpia(null), 1e-3f)
    }

    @Test fun text_is_the_same_curve_times_font_scale() {
        val m = GameMetrics.of(360, 800, densityDpi = 440, fontScale = 1.3f)
        GameScreen.update(m)
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.logssp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.logsspa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f * 1.3f, 48f.loghsp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f * 1.3f, 48f.logwsp(null), 1e-3f)
        assertEquals(48f.logssp(null), 48.logssp(null), 0f)
        GameScreen.update(GameMetrics.of(300, 500, densityDpi = 440, fontScale = 1.3f, isFullscreen = false))
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.logsspi(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.logsspia(null), 1e-3f)
    }
}
