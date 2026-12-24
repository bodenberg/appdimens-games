package com.appdimens.games.fill

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Fill strategy — code-side extensions (`flsdp`/`flhdp`/`flwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateFillDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Fill — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateFillDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateFillDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateFillDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Fill: scaled by smallest width (cover max-ratio), in px. */
fun Float.flsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.flsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.flsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.flsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [flsdp]. */
fun Float.flsdpPx(context: Context?): Float = flsdp(context)

/** Height-axis variant, in px. */
fun Float.flhdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [flhdp]. */
fun Float.flhdpPx(context: Context?): Float = flhdp(context)

/** Width-axis variant, in px. */
fun Float.flwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [flwdp]. */
fun Float.flwdpPx(context: Context?): Float = flwdp(context)

/** Int receivers. */
fun Int.flsdp(context: Context?): Float = toFloat().flsdp(context)
fun Int.flsdpPx(context: Context?): Float = toFloat().flsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.flssp(context: Context?): Float = livePx(this, text = true)
fun Float.flsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.flsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.flsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.flhsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.flwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.flssp(context: Context?): Float = toFloat().flssp(context)
