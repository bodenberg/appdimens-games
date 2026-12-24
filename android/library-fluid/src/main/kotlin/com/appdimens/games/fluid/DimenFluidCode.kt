package com.appdimens.games.fluid

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Fluid strategy — code-side extensions (`fsdp`/`fhdp`/`fwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateFluidDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Fluid — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateFluidDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateFluidDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateFluidDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Fluid: scaled by smallest width (lerp band 320–768), in px. */
fun Float.fsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.fsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.fsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.fsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [fsdp]. */
fun Float.fsdpPx(context: Context?): Float = fsdp(context)

/** Height-axis variant, in px. */
fun Float.fhdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [fhdp]. */
fun Float.fhdpPx(context: Context?): Float = fhdp(context)

/** Width-axis variant, in px. */
fun Float.fwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [fwdp]. */
fun Float.fwdpPx(context: Context?): Float = fwdp(context)

/** Int receivers. */
fun Int.fsdp(context: Context?): Float = toFloat().fsdp(context)
fun Int.fsdpPx(context: Context?): Float = toFloat().fsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.fssp(context: Context?): Float = livePx(this, text = true)
fun Float.fsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.fsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.fsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.fhsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.fwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.fssp(context: Context?): Float = toFloat().fssp(context)
