package com.appdimens.games.power

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Power strategy — code-side extensions (`pwsdp`/`pwhdp`/`pwwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculatePowerDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Power — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculatePowerDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculatePowerDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculatePowerDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Power: scaled by smallest width (b·(sw/300)^0.75), in px. */
fun Float.pwsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.pwsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.pwsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.pwsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [pwsdp]. */
fun Float.pwsdpPx(context: Context?): Float = pwsdp(context)

/** Height-axis variant, in px. */
fun Float.pwhdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [pwhdp]. */
fun Float.pwhdpPx(context: Context?): Float = pwhdp(context)

/** Width-axis variant, in px. */
fun Float.pwwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [pwwdp]. */
fun Float.pwwdpPx(context: Context?): Float = pwwdp(context)

/** Int receivers. */
fun Int.pwsdp(context: Context?): Float = toFloat().pwsdp(context)
fun Int.pwsdpPx(context: Context?): Float = toFloat().pwsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.pwssp(context: Context?): Float = livePx(this, text = true)
fun Float.pwsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.pwsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.pwsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.pwhsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.pwwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.pwssp(context: Context?): Float = toFloat().pwssp(context)
