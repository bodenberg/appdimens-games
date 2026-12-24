package com.appdimens.games.logarithmic.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Logarithmic strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Logarithmic — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculateLogarithmicDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Logarithmic scaled dp. */
@get:Composable
val Float.logsdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.logsdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.logsdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.logsdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.logsdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.loghdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.logwdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.logsdp: Dp get() = toFloat().logsdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.logssp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.logsspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.logsspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.logsspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.loghsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.logwsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.logssp: TextUnit get() = toFloat().logssp
