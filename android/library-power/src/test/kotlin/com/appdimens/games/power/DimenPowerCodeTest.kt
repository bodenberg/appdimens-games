package com.appdimens.games.power

import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * [EN] Power code-side extensions return **px** (family convention).
 * [PT] As extensões code de Power retornam **px** (convenção da família).
 */
class DimenPowerCodeTest {

    @After fun tearDown() = GameScreen.update(GameMetrics.DEFAULT)

    private fun publish(w: Int, h: Int, fullscreen: Boolean = true): GameMetrics =
        GameMetrics.of(w, h, densityDpi = 440, isFullscreen = fullscreen) // density 2.75
            .also { GameScreen.update(it) }

    private fun dp(m: GameMetrics, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float =
        GameMath.calculatePowerDp(48f, m, applyAspectRatio = ar, qualifier = q)

    @Test fun live_variants_return_px() {
        val m = publish(360, 800)
        assertEquals(dp(m) * 2.75f, 48f.pwsdp(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f, 48f.pwsdpa(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f, 48f.pwhdp(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f, 48f.pwwdp(null), 1e-3f)
        assertEquals(48f.pwsdp(null), 48.pwsdp(null), 0f)
    }

    @Test fun px_names_are_synonyms() {
        publish(800, 360)
        assertEquals(48f.pwsdp(null), 48f.pwsdpPx(null), 0f)
        assertEquals(48f.pwhdp(null), 48f.pwhdpPx(null), 0f)
        assertEquals(48f.pwwdp(null), 48f.pwwdpPx(null), 0f)
        assertEquals(48.pwsdp(null), 48.pwsdpPx(null), 0f)
    }

    @Test fun invariant_variants_return_px_of_the_fullscreen_reference() {
        val anchor = publish(360, 800)
        publish(300, 500, fullscreen = false)
        assertEquals(dp(anchor) * 2.75f, 48f.pwsdpi(null), 1e-3f)
        assertEquals(dp(anchor, ar = true) * 2.75f, 48f.pwsdpia(null), 1e-3f)
    }
}
