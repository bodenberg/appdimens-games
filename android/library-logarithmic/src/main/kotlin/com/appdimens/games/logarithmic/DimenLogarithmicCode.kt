package com.appdimens.games.logarithmic

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Logarithmic strategy — code-side extensions (`logsdp`/`loghdp`/`logwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateLogarithmicDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Logarithmic — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateLogarithmicDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateLogarithmicDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateLogarithmicDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Logarithmic: scaled by smallest width (Weber-Fechner), in px. */
fun Float.logsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.logsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.logsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.logsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [logsdp]. */
fun Float.logsdpPx(context: Context?): Float = logsdp(context)

/** Height-axis variant, in px. */
fun Float.loghdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [loghdp]. */
fun Float.loghdpPx(context: Context?): Float = loghdp(context)

/** Width-axis variant, in px. */
fun Float.logwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [logwdp]. */
fun Float.logwdpPx(context: Context?): Float = logwdp(context)

/** Int receivers. */
fun Int.logsdp(context: Context?): Float = toFloat().logsdp(context)
fun Int.logsdpPx(context: Context?): Float = toFloat().logsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.logssp(context: Context?): Float = livePx(this, text = true)
fun Float.logsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.logsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.logsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.loghsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.logwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.logssp(context: Context?): Float = toFloat().logssp(context)
