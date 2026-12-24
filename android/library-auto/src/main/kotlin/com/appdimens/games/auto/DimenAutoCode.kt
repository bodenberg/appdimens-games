package com.appdimens.games.auto

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Auto strategy — code-side extensions (`asdp`/`ahdp`/`awdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateAutoDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Auto — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateAutoDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateAutoDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateAutoDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Auto: scaled by smallest width (linear ≤480 then log), in px. */
fun Float.asdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.asdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.asdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.asdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [asdp]. */
fun Float.asdpPx(context: Context?): Float = asdp(context)

/** Height-axis variant, in px. */
fun Float.ahdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [ahdp]. */
fun Float.ahdpPx(context: Context?): Float = ahdp(context)

/** Width-axis variant, in px. */
fun Float.awdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [awdp]. */
fun Float.awdpPx(context: Context?): Float = awdp(context)

/** Int receivers. */
fun Int.asdp(context: Context?): Float = toFloat().asdp(context)
fun Int.asdpPx(context: Context?): Float = toFloat().asdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.assp(context: Context?): Float = livePx(this, text = true)
fun Float.asspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.asspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.asspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.ahsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.awsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.assp(context: Context?): Float = toFloat().assp(context)
