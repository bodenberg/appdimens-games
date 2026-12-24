package com.appdimens.games.fluid.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Fluid strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Fluid — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculateFluidDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Fluid scaled dp. */
@get:Composable
val Float.fsdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.fsdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.fsdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.fsdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.fsdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.fhdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.fwdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.fsdp: Dp get() = toFloat().fsdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.fssp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.fsspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.fsspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.fsspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.fhsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.fwsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.fssp: TextUnit get() = toFloat().fssp
