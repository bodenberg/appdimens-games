package com.appdimens.games.interpolated

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Interpolated strategy — code-side extensions (`isdp`/`ihdp`/`iwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateInterpolatedDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Interpolated — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateInterpolatedDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateInterpolatedDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateInterpolatedDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Interpolated: scaled by smallest width (midpoint base↔linear), in px. */
fun Float.isdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.isdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.isdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.isdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [isdp]. */
fun Float.isdpPx(context: Context?): Float = isdp(context)

/** Height-axis variant, in px. */
fun Float.ihdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [ihdp]. */
fun Float.ihdpPx(context: Context?): Float = ihdp(context)

/** Width-axis variant, in px. */
fun Float.iwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [iwdp]. */
fun Float.iwdpPx(context: Context?): Float = iwdp(context)

/** Int receivers. */
fun Int.isdp(context: Context?): Float = toFloat().isdp(context)
fun Int.isdpPx(context: Context?): Float = toFloat().isdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.issp(context: Context?): Float = livePx(this, text = true)
fun Float.isspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.isspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.isspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.ihsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.iwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.issp(context: Context?): Float = toFloat().issp(context)
