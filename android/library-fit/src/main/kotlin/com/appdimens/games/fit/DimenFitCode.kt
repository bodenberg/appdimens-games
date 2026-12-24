package com.appdimens.games.fit

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] Fit strategy — code-side extensions (`ftsdp`/`fthdp`/`ftwdp` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.calculateFitDp(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia Fit — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.calculateFitDp(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.calculateFitDp(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.calculateFitDp(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}

/** Fit: scaled by smallest width (letterbox min-ratio), in px. */
fun Float.ftsdp(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.ftsdpa(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.ftsdpi(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.ftsdpia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [ftsdp]. */
fun Float.ftsdpPx(context: Context?): Float = ftsdp(context)

/** Height-axis variant, in px. */
fun Float.fthdp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [fthdp]. */
fun Float.fthdpPx(context: Context?): Float = fthdp(context)

/** Width-axis variant, in px. */
fun Float.ftwdp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [ftwdp]. */
fun Float.ftwdpPx(context: Context?): Float = ftwdp(context)

/** Int receivers. */
fun Int.ftsdp(context: Context?): Float = toFloat().ftsdp(context)
fun Int.ftsdpPx(context: Context?): Float = toFloat().ftsdpPx(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.ftssp(context: Context?): Float = livePx(this, text = true)
fun Float.ftsspa(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.ftsspi(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.ftsspia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.fthsp(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.ftwsp(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.ftssp(context: Context?): Float = toFloat().ftssp(context)
