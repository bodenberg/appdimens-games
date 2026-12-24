package com.appdimens.games.percent

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Percent strategy — code-side extensions (`psdp`/`phdp`/`pwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculatePercentDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Percent — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculatePercentDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = GameScreen.metrics()
    return GameMath.toPx(GameMath.calculatePercentDp(base, m, applyAspectRatio = ar, qualifier = q), m)
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculatePercentDp(base, m, applyAspectRatio = ar)
    return GameMath.toPx(dp, m)
}

/** Percent: scaled by smallest width (b·(d/300)), in px. */
fun Float.psdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.psdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.psdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.psdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [psdp]. */
fun Float.psdpPx(context: Context?): Float = psdp(context)

/** Height-axis variant, in px. */
fun Float.phdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [phdp]. */
fun Float.phdpPx(context: Context?): Float = phdp(context)

/** Width-axis variant, in px. */
fun Float.pwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [pwdp]. */
fun Float.pwdpPx(context: Context?): Float = pwdp(context)

/** Int receivers. */
fun Int.psdp(context: Context?): Float = toFloat().psdp(context)
fun Int.psdpPx(context: Context?): Float = toFloat().psdpPx(context)
