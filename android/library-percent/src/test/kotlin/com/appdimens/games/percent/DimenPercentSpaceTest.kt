package com.appdimens.games.percent

import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Test

/** [EN] Literal screen percentage, in px. [PT] Percentual literal da tela, em px. */
class DimenPercentSpaceTest {

    @After fun tearDown() = GameScreen.update(GameMetrics.DEFAULT)

    @Test fun space_is_a_percentage_of_the_window_in_px() {
        GameScreen.update(GameMetrics.of(800, 400, densityDpi = 440)) // density 2.75
        assertEquals(80f * 2.75f, 10.spaceW(null), 1e-3f)
        assertEquals(40f * 2.75f, 10.spaceSw(null), 1e-3f)
        assertEquals(40f * 2.75f, 10.spaceH(null), 1e-3f)
        assertEquals(100f * 2.75f, 12.5f.spaceW(null), 1e-3f)
        assertEquals(0f, Float.NaN.spaceWi(null), 0f)
    }

    @Test fun invariant_space_keeps_the_fullscreen_reference() {
        GameScreen.update(GameMetrics.of(400, 800, densityDpi = 440))
        GameScreen.update(GameMetrics.of(400, 300, densityDpi = 440, isFullscreen = false))
        assertEquals(80f * 2.75f, 10.spaceHi(null), 1e-3f)
        assertEquals(30f * 2.75f, 10.spaceH(null), 1e-3f)
    }
}
