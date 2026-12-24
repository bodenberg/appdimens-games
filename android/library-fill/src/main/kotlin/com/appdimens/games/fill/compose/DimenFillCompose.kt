package com.appdimens.games.fill.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Fill strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Fill — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculateFillDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Fill scaled dp. */
@get:Composable
val Float.flsdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.flsdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.flsdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.flsdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.flsdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.flhdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.flwdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.flsdp: Dp get() = toFloat().flsdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.flssp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.flsspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.flsspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.flsspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.flhsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.flwsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.flssp: TextUnit get() = toFloat().flssp
