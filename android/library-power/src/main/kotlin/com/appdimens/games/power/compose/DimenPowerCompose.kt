package com.appdimens.games.power.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] Power strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia Power — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.calculatePowerDp(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}

/** Power scaled dp. */
@get:Composable
val Float.pwsdp: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.pwsdpa: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.pwsdpi: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.pwsdpia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.pwsdppx: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.pwhdp: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.pwwdp: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.pwsdp: Dp get() = toFloat().pwsdp

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.pwssp: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.pwsspa: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.pwsspi: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.pwsspia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.pwhsp: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.pwwsp: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.pwssp: TextUnit get() = toFloat().pwssp
