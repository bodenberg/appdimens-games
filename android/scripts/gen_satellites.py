#!/usr/bin/env python3
"""Generates the AppDimens Games satellite strategy modules (code + compose + code tests)."""
import os, stat

ROOT = os.path.join(os.path.dirname(__file__), "..")

# name: (package-suffix, main-stem, h-stem, w-stem, kernel, extra)
STRATEGIES = {
    "percent":      ("percent",      "psdp",   "phdp",   "pwdp",   "calculatePercentDp",      True),
    "power":        ("power",        "pwsdp",  "pwhdp",  "pwwdp",  "calculatePowerDp",        False),
    "fluid":        ("fluid",        "fsdp",   "fhdp",   "fwdp",   "calculateFluidDp",        False),
    "auto":         ("auto",         "asdp",   "ahdp",   "awdp",   "calculateAutoDp",         False),
    "diagonal":     ("diagonal",     "dgsdp",  "dghdp",  "dgwdp",  "calculateDiagonalDp",     False),
    "fill":         ("fill",         "flsdp",  "flhdp",  "flwdp",  "calculateFillDp",         False),
    "fit":          ("fit",          "ftsdp",  "fthdp",  "ftwdp",  "calculateFitDp",          False),
    "interpolated": ("interpolated", "isdp",   "ihdp",   "iwdp",   "calculateInterpolatedDp", False),
    "logarithmic":  ("logarithmic",  "logsdp", "loghdp", "logwdp", "calculateLogarithmicDp",  False),
    "perimeter":    ("perimeter",    "prsdp",  "prhdp",  "prwdp",  "calculatePerimeterDp",    False),
    "density":      ("density",      "dsdp",   "dhdp",   "dwdp",   "calculateDensityDp",      False),
}

BUILD_GRADLE = """plugins {
    alias(libs.plugins.android.library)
    alias(libs.plugins.kotlin.android)
    alias(libs.plugins.kotlin.compose)
    alias(libs.plugins.vanniktech.maven.publish)
}

android {
    namespace = "com.appdimens.games.__PKG__"
    compileSdk = 35
    defaultConfig { minSdk = 24 }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
}

dependencies {
    api(project(":library"))
    testImplementation(libs.junit)
}
"""

CODE_TMPL = '''package com.appdimens.games.{pkg}

import android.content.Context
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath

/**
 * [EN] {title} strategy — code-side extensions (`{stem}`/`{hstem}`/`{wstem}` + `a` AR,
 * `i` resize-invariant, `ia`). Results are **pixels**, like the core `sdp` family and
 * appdimens-dynamic; the `Px` names are kept as synonyms. For dp use
 * `GameMath.{kernel}(value, GameScreen.metrics())`. Values read the live [GameScreen]
 * snapshot and adjust automatically on window resize; `i` variants stay anchored to the
 * frozen fullscreen reference.
 *
 * [PT] Estratégia {title} — extensões fora do Compose. O resultado é em **pixels**, como na
 * família `sdp` do core e no appdimens-dynamic; os nomes `Px` são mantidos como sinônimos.
 * Para dp use `GameMath.{kernel}(valor, GameScreen.metrics())`. Os valores leem o
 * snapshot vivo e se ajustam no redimensionamento; variantes `i` permanecem na referência
 * fullscreen.
 */
private fun livePx(
    base: Float, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH, text: Boolean = false,
): Float {{
    val m = GameScreen.metrics()
    val px = GameMath.toPx(GameMath.{kernel}(base, m, applyAspectRatio = ar, qualifier = q), m)
    return if (text) px * m.fontScale else px
}}

/** `i` variants: same reference as the core `sdpi` ([GameScreen.invariantMetrics]), in px. */
private fun invariantPx(base: Float, ar: Boolean, text: Boolean = false): Float {{
    val m = GameScreen.invariantMetrics()
    val dp = if (!m.isFullscreen) base else GameMath.{kernel}(base, m, applyAspectRatio = ar)
    val px = GameMath.toPx(dp, m)
    return if (text) px * m.fontScale else px
}}

/** {title}: scaled by smallest width ({formula}), in px. */
fun Float.{stem}(context: Context?): Float = livePx(this)

/** AR-aware variant (`a`), in px. */
fun Float.{stem}a(context: Context?): Float = livePx(this, ar = true)

/** Resize-invariant variant (`i`), in px. */
fun Float.{stem}i(context: Context?): Float = invariantPx(this, ar = false)

/** Invariant + AR (`ia`), in px. */
fun Float.{stem}ia(context: Context?): Float = invariantPx(this, ar = true)

/** Synonym of [{stem}]. */
fun Float.{stem}Px(context: Context?): Float = {stem}(context)

/** Height-axis variant, in px. */
fun Float.{hstem}(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT)

/** Synonym of [{hstem}]. */
fun Float.{hstem}Px(context: Context?): Float = {hstem}(context)

/** Width-axis variant, in px. */
fun Float.{wstem}(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH)

/** Synonym of [{wstem}]. */
fun Float.{wstem}Px(context: Context?): Float = {wstem}(context)

/** Int receivers. */
fun Int.{stem}(context: Context?): Float = toFloat().{stem}(context)
fun Int.{stem}Px(context: Context?): Float = toFloat().{stem}Px(context)

// ─── Text: same curve × system font scale, in px (like the core `ssp`) ─────

fun Float.{tstem}(context: Context?): Float = livePx(this, text = true)
fun Float.{tstem}a(context: Context?): Float = livePx(this, ar = true, text = true)
fun Float.{tstem}i(context: Context?): Float = invariantPx(this, ar = false, text = true)
fun Float.{tstem}ia(context: Context?): Float = invariantPx(this, ar = true, text = true)

/** Height-axis text. */
fun Float.{thstem}(context: Context?): Float = livePx(this, q = DpQualifier.HEIGHT, text = true)

/** Width-axis text. */
fun Float.{twstem}(context: Context?): Float = livePx(this, q = DpQualifier.WIDTH, text = true)

fun Int.{tstem}(context: Context?): Float = toFloat().{tstem}(context)
'''

TEST_TMPL = '''package com.appdimens.games.{pkg}

import com.appdimens.games.common.DpQualifier
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import com.appdimens.games.math.GameMath
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * [EN] {title} code-side extensions return **px** (family convention).
 * [PT] As extensões code de {title} retornam **px** (convenção da família).
 */
class Dimen{cls}CodeTest {{

    @After fun tearDown() = GameScreen.update(GameMetrics.DEFAULT)

    private fun publish(w: Int, h: Int, fullscreen: Boolean = true): GameMetrics =
        GameMetrics.of(w, h, densityDpi = 440, isFullscreen = fullscreen) // density 2.75
            .also {{ GameScreen.update(it) }}

    private fun dp(m: GameMetrics, ar: Boolean = false, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float =
        GameMath.{kernel}(48f, m, applyAspectRatio = ar, qualifier = q)

    @Test fun live_variants_return_px() {{
        val m = publish(360, 800)
        assertEquals(dp(m) * 2.75f, 48f.{stem}(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f, 48f.{stem}a(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f, 48f.{hstem}(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f, 48f.{wstem}(null), 1e-3f)
        assertEquals(48f.{stem}(null), 48.{stem}(null), 0f)
    }}

    @Test fun px_names_are_synonyms() {{
        publish(800, 360)
        assertEquals(48f.{stem}(null), 48f.{stem}Px(null), 0f)
        assertEquals(48f.{hstem}(null), 48f.{hstem}Px(null), 0f)
        assertEquals(48f.{wstem}(null), 48f.{wstem}Px(null), 0f)
        assertEquals(48.{stem}(null), 48.{stem}Px(null), 0f)
    }}

    @Test fun invariant_variants_return_px_of_the_fullscreen_reference() {{
        val anchor = publish(360, 800)
        publish(300, 500, fullscreen = false)
        assertEquals(dp(anchor) * 2.75f, 48f.{stem}i(null), 1e-3f)
        assertEquals(dp(anchor, ar = true) * 2.75f, 48f.{stem}ia(null), 1e-3f)
    }}

    @Test fun text_is_the_same_curve_times_font_scale() {{
        val m = GameMetrics.of(360, 800, densityDpi = 440, fontScale = 1.3f)
        GameScreen.update(m)
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.{tstem}(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.{tstem}a(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.HEIGHT) * 2.75f * 1.3f, 48f.{thstem}(null), 1e-3f)
        assertEquals(dp(m, q = DpQualifier.WIDTH) * 2.75f * 1.3f, 48f.{twstem}(null), 1e-3f)
        assertEquals(48f.{tstem}(null), 48.{tstem}(null), 0f)
        GameScreen.update(GameMetrics.of(300, 500, densityDpi = 440, fontScale = 1.3f, isFullscreen = false))
        assertEquals(dp(m) * 2.75f * 1.3f, 48f.{tstem}i(null), 1e-3f)
        assertEquals(dp(m, ar = true) * 2.75f * 1.3f, 48f.{tstem}ia(null), 1e-3f)
    }}
}}
'''

COMPOSE_TMPL = '''package com.appdimens.games.{pkg}.compose

import androidx.compose.runtime.Composable
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.common.DpQualifier
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.math.GameMath

/**
 * [EN] {title} strategy — Compose extensions. Reactive by design: any window resize
 * recomputes via [LocalDimenMetrics]. Suffixes: `a` (aspect ratio), `i` (resize-invariant).
 *
 * [PT] Estratégia {title} — extensões Compose. Reativas por definição: qualquer
 * redimensionamento recomputa via [LocalDimenMetrics].
 */

@Composable
private fun compute(b: Float, inv: Boolean, ar: Boolean, q: DpQualifier = DpQualifier.SMALL_WIDTH): Float {{
    val m = LocalDimenMetrics.current
    if (inv && !m.isFullscreen) return b
    val v = GameMath.{kernel}(b, m, applyAspectRatio = ar, qualifier = q)
    return v
}}

/** {title} scaled dp. */
@get:Composable
val Float.{stem}: Dp get() = compute(this, false, false).dp

@get:Composable
val Float.{stem}a: Dp get() = compute(this, false, true).dp

@get:Composable
val Float.{stem}i: Dp get() = compute(this, true, false).dp

@get:Composable
val Float.{stem}ia: Dp get() = compute(this, true, true).dp

@get:Composable
val Float.{stem}px: Float get() = compute(this, false, false) * LocalDimenMetrics.current.density

@get:Composable
val Float.{hstem}: Dp get() = compute(this, false, false, DpQualifier.HEIGHT).dp

@get:Composable
val Float.{wstem}: Dp get() = compute(this, false, false, DpQualifier.WIDTH).dp

@get:Composable
val Int.{stem}: Dp get() = toFloat().{stem}

// ─── Text: same curve in sp (Compose applies the system font scale) ────────

@get:Composable
val Float.{tstem}: TextUnit get() = compute(this, false, false).sp

@get:Composable
val Float.{tstem}a: TextUnit get() = compute(this, false, true).sp

@get:Composable
val Float.{tstem}i: TextUnit get() = compute(this, true, false).sp

@get:Composable
val Float.{tstem}ia: TextUnit get() = compute(this, true, true).sp

@get:Composable
val Float.{thstem}: TextUnit get() = compute(this, false, false, DpQualifier.HEIGHT).sp

@get:Composable
val Float.{twstem}: TextUnit get() = compute(this, false, false, DpQualifier.WIDTH).sp

@get:Composable
val Int.{tstem}: TextUnit get() = toFloat().{tstem}
'''

FORMULAS = {
    "percent": "b·(d/300)", "power": "b·(sw/300)^0.75", "fluid": "lerp band 320–768",
    "auto": "linear ≤480 then log", "diagonal": "b·diag/611.63", "fill": "cover max-ratio",
    "fit": "letterbox min-ratio", "interpolated": "midpoint base↔linear", "logarithmic": "Weber-Fechner",
    "perimeter": "b·(min+max)/833", "density": "b·dpi/160",
}
TITLES = {k: k.capitalize() for k in STRATEGIES}

def write(path, content):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(content)

for name, (pkg, stem, hstem, wstem, kernel, has_space) in STRATEGIES.items():
    mod = f"{ROOT}/library-{name}"
    # Existing build files carry the publishing setup: never overwrite them.
    if not os.path.exists(f"{mod}/build.gradle.kts"):
        write(f"{mod}/build.gradle.kts", BUILD_GRADLE.replace("__PKG__", pkg))
    ctx = dict(pkg=pkg, cls=pkg.capitalize(), stem=stem, hstem=hstem, wstem=wstem, kernel=kernel,
               tstem=stem[:-2] + "sp", thstem=hstem[:-2] + "sp", twstem=wstem[:-2] + "sp",
               title=TITLES[name], formula=FORMULAS[name])
    write(f"{mod}/src/main/kotlin/com/appdimens/games/{pkg}/Dimen{pkg.capitalize()}Code.kt",
          CODE_TMPL.format(**ctx))
    write(f"{mod}/src/test/kotlin/com/appdimens/games/{pkg}/Dimen{pkg.capitalize()}CodeTest.kt",
          TEST_TMPL.format(**ctx))
    write(f"{mod}/src/main/kotlin/com/appdimens/games/{pkg}/compose/Dimen{pkg.capitalize()}Compose.kt",
          COMPOSE_TMPL.format(**ctx))
    print(f"[gen] library-{name}")

print("done")
