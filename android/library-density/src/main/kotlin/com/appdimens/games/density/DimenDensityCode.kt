package com.appdimens.games.density

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Density strategy — code-side extensions (`dsdp`/`dhdp`/`dwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateDensityDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Density — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateDensityDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateDensityDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateDensityDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Density: scaled by smallest width (b·dpi/160), in px. */
fun Float.dsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.dsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.dsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.dsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [dsdp]. */
fun Float.dsdpPx(context: Context?): Float = dsdp(context)

/** Height-axis variant, in px. */
fun Float.dhdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [dhdp]. */
fun Float.dhdpPx(context: Context?): Float = dhdp(context)

/** Width-axis variant, in px. */
fun Float.dwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [dwdp]. */
fun Float.dwdpPx(context: Context?): Float = dwdp(context)

/** Int receivers. */
fun Int.dsdp(context: Context?): Float = toFloat().dsdp(context)
fun Int.dsdpPx(context: Context?): Float = toFloat().dsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.dssp(context: Context?): Float = livePx(this, text = true)
fun Float.dsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.dsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.dsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.dhsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.dwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.dssp(context: Context?): Float = toFloat().dssp(context)
