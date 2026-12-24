package com.appdimens.games.percent

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Literal screen percentage in **px**: `10.spaceW(ctx)` = 10% of the window width.
 * Family parity with appdimens-dynamic. `i` uses the frozen fullscreen reference; if the app was
 * never fullscreen it returns the number itself as dp, in px (family semantics).
 *
 * [PT] Percentual literal da tela em **px**: `10.spaceW(ctx)` = 10% da largura da janela.
 * Paridade com o appdimens-dynamic. `i` usa a referência fullscreen congelada; se o app nunca
 * esteve em tela cheia, devolve o próprio número como dp, em px (semântica da família).
 */
private fun spacePx(percent: Float, q: DpQualifier): Float {
    val m = GameScreen.metrics()
    return GameMath.toPx(GameMath.percentOfAxisDp(percent, m, q), m)
}

private fun spaceInvariantPx(percent: Float, q: DpQualifier): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (m.isFullscreen || !percent.isFinite()) GameMath.percentOfAxisDp(percent, m, q) else percent
    return GameMath.toPx(dp, m)
}

/** Percent of the window width, in px. */
fun Number.spaceW(context: Context?): Float = spacePx(toFloat(), DpQualifier.WIDTH)
fun Number.spaceWi(context: Context?): Float = spaceInvariantPx(toFloat(), DpQualifier.WIDTH)

/** Percent of the window smallest width, in px. */
fun Number.spaceSw(context: Context?): Float = spacePx(toFloat(), DpQualifier.SMALL_WIDTH)
fun Number.spaceSwi(context: Context?): Float = spaceInvariantPx(toFloat(), DpQualifier.SMALL_WIDTH)

/** Percent of the window height, in px. */
fun Number.spaceH(context: Context?): Float = spacePx(toFloat(), DpQualifier.HEIGHT)
fun Number.spaceHi(context: Context?): Float = spaceInvariantPx(toFloat(), DpQualifier.HEIGHT)
