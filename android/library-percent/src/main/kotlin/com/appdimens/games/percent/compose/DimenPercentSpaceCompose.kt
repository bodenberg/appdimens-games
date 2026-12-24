package com.appdimens.games.percent.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Literal screen percentage: `10.spaceW` = 10% of the window width. `i` returns the number
 * itself as dp in a resized window, like the other Compose `i` tokens.
 *
 * [PT] Percentual literal da tela: `10.spaceW` = 10% da largura da janela. `i` devolve o próprio
 * número como dp em janela redimensionada, como os outros tokens `i` do Compose.
 */
@Composable
private fun space(percent: Float, inv: Boolean, q: DpQualifier): Dp {
    val m = LocalDimenMetrics.current
    return (if (inv && !m.isFullscreen && percent.isFinite()) percent else GameMath.percentOfAxisDp(percent, m, q)).dp
}

/** Percent of the window width. */
@get:Composable
val Number.spaceW: Dp get() = space(toFloat(), false, DpQualifier.WIDTH)

@get:Composable
val Number.spaceWi: Dp get() = space(toFloat(), true, DpQualifier.WIDTH)

/** Percent of the window smallest width. */
@get:Composable
val Number.spaceSw: Dp get() = space(toFloat(), false, DpQualifier.SMALL_WIDTH)

@get:Composable
val Number.spaceSwi: Dp get() = space(toFloat(), true, DpQualifier.SMALL_WIDTH)

/** Percent of the window height. */
@get:Composable
val Number.spaceH: Dp get() = space(toFloat(), false, DpQualifier.HEIGHT)

@get:Composable
val Number.spaceHi: Dp get() = space(toFloat(), true, DpQualifier.HEIGHT)
