package com.appdimens.games.diagonal.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Diagonal strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Diagonal — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculateDiagonalDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Diagonal scaled dp. */
@get:Composable
val Float.dgsdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.dgsdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.dgsdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.dgsdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.dgsdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.dghdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.dgwdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.dgsdp: Dp get() = toFloat().dgsdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.dgssp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.dgsspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.dgsspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.dgsspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.dghsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.dgwsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.dgssp: TextUnit get() = toFloat().dgssp
