package com.appdimens.games.auto.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Auto strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Auto — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculateAutoDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Auto scaled dp. */
@get:Composable
val Float.asdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.asdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.asdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.asdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.asdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.ahdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.awdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.asdp: Dp get() = toFloat().asdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.assp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.asspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.asspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.asspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.ahsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.awsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.assp: TextUnit get() = toFloat().assp
