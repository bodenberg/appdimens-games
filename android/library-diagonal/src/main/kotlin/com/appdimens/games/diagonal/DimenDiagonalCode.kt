package com.appdimens.games.diagonal

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Diagonal strategy — code-side extensions (`dgsdp`/`dghdp`/`dgwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateDiagonalDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Diagonal — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateDiagonalDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateDiagonalDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateDiagonalDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Diagonal: scaled by smallest width (b·diag/611.63), in px. */
fun Float.dgsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.dgsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.dgsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.dgsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [dgsdp]. */
fun Float.dgsdpPx(context: Context?): Float = dgsdp(context)

/** Height-axis variant, in px. */
fun Float.dghdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [dghdp]. */
fun Float.dghdpPx(context: Context?): Float = dghdp(context)

/** Width-axis variant, in px. */
fun Float.dgwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [dgwdp]. */
fun Float.dgwdpPx(context: Context?): Float = dgwdp(context)

/** Int receivers. */
fun Int.dgsdp(context: Context?): Float = toFloat().dgsdp(context)
fun Int.dgsdpPx(context: Context?): Float = toFloat().dgsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.dgssp(context: Context?): Float = livePx(this, text = true)
fun Float.dgsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.dgsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.dgsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.dghsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.dgwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.dgssp(context: Context?): Float = toFloat().dgssp(context)
