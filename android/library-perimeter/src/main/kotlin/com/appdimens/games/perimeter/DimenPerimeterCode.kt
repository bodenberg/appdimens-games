package com.appdimens.games.perimeter

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Perimeter strategy — code-side extensions (`prsdp`/`prhdp`/`prwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculatePerimeterDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Perimeter — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculatePerimeterDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculatePerimeterDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculatePerimeterDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Perimeter: scaled by smallest width (b·(min+max)/833), in px. */
fun Float.prsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.prsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.prsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.prsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [prsdp]. */
fun Float.prsdpPx(context: Context?): Float = prsdp(context)

/** Height-axis variant, in px. */
fun Float.prhdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [prhdp]. */
fun Float.prhdpPx(context: Context?): Float = prhdp(context)

/** Width-axis variant, in px. */
fun Float.prwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [prwdp]. */
fun Float.prwdpPx(context: Context?): Float = prwdp(context)

/** Int receivers. */
fun Int.prsdp(context: Context?): Float = toFloat().prsdp(context)
fun Int.prsdpPx(context: Context?): Float = toFloat().prsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.prssp(context: Context?): Float = livePx(this, text = true)
fun Float.prsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.prsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.prsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.prhsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.prwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.prssp(context: Context?): Float = toFloat().prssp(context)
