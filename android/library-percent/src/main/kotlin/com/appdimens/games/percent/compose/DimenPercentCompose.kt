package com.appdimens.games.percent.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Percent strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Percent — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculatePercentDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Percent scaled dp. */
@get:Composable
val Float.psdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.psdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.psdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.psdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.psdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.phdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.pwdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.psdp: Dp get() = toFloat().psdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.pssp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.psspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.psspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.psspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.phsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.pwsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.pssp: TextUnit get() = toFloat().pssp
