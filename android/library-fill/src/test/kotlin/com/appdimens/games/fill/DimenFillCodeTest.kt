package com.appdimens.games.fill

import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * [EN] Fill code-side extensions return **px** (family convention).
 * [PT] As extensões code de Fill retornam **px** (convenção da família).
 */
class DimenFillCodeTest {

    @After fun tearDown() = GameScreen.update(GameMetrics.DEFAULT)

    private fun publish(w: Int, h: Int, fullscreen: Boolean = true): GameMetrics =
        GameMetrics.of(w, h, densityDpi = 440, isFullscreen = fullscreen) // density 2.75
            .also { GameScreen.update(it) }

    private fun dp(m: GameMetrics, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float =
        GameMath.calculateFillDp(48f, m, applyAspectRatio = ar, qualifier = q)

    @Test fun live_variants_return_px() {
        val m = publish(360, 800)
        assertEquals(dp(m) * 2.75f, 48f.flsdp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f, 48f.flsdpa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f, 48f.flhdp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f, 48f.flwdp(null), 1e-3f)
        assertEquals(48f.flsdp(null), 48.flsdp(null), 0f)
    }

    @Test fun px_names_are_synonyms() {
        publish(800, 360)
        assertEquals(48f.flsdp(null), 48f.flsdpPx(null), 0f)
        assertEquals(48f.flhdp(null), 48f.flhdpPx(null), 0f)
        assertEquals(48f.flwdp(null), 48f.flwdpPx(null), 0f)
        assertEquals(48.flsdp(null), 48.flsdpPx(null), 0f)
    }

    @Test fun invariant_variants_return_px_of_the_fullscreen_reference() {
        val anchor = publish(360, 800)
        publish(300, 500, fullscreen = false)
        assertEquals(dp(anchor) * 2.75f, 48f.flsdpi(null), 1e-3f)
        assertEquals(dp(anchor, ar = true) * 2.75f, 48f.flsdpia(null), 1e-3f)
    }

    @Test fun text_is_the_same_curve_times_font_scale() {
        val m = GameMetrics.of(360, 800, densityDpi = 440, fontScale = 1.3f)
        GameScreen.update(m)
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.flssp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.flsspa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f * 1.3f, 48f.flhsp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f * 1.3f, 48f.flwsp(null), 1e-3f)
        assertEquals(48f.flssp(null), 48.flssp(null), 0f)
        GameScreen.update(GameMetrics.of(300, 500, densityDpi = 440, fontScale = 1.3f, isFullscreen = false))
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.flsspi(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.flsspia(null), 1e-3f)
    }
}
