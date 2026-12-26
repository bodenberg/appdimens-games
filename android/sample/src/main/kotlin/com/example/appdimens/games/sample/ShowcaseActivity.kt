package com.example.appdimens.games.sample

import android.content.pm.ActivityInfo
import android.os.Bundle
import android.util.DisplayMetrics
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipRect
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.unit.Density
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.appdimens.games.auto.compose.asdp
import com.appdimens.games.code.sdpRotate
import com.appdimens.games.common.Orientation
import com.appdimens.games.compose.AppDimensProvider
import com.appdimens.games.compose.LocalDimenMetrics
import com.appdimens.games.compose.custom.cdp
import com.appdimens.games.compose.custom.csp
import com.appdimens.games.compose.custom.explainCurrent
import com.appdimens.games.compose.hdp
import com.appdimens.games.compose.sdp
import com.appdimens.games.compose.sdpa
import com.appdimens.games.compose.sdpi
import com.appdimens.games.compose.semPx
import com.appdimens.games.compose.ssp
import com.appdimens.games.compose.sspi
import com.appdimens.games.compose.wdp
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.custom.CustomPresets
import com.appdimens.games.custom.DeviceClass
import com.appdimens.games.custom.ScalingStrategies
import com.appdimens.games.custom.ScalingStrategy
import com.appdimens.games.custom.ScalingStrategyJson
import com.appdimens.games.custom.scalingStrategy
import com.appdimens.games.density.compose.dsdp
import com.appdimens.games.diagonal.compose.dgsdp
import com.appdimens.games.fill.compose.flsdp
import com.appdimens.games.fit.compose.ftsdp
import com.appdimens.games.fluid.compose.fsdp
import com.appdimens.games.interpolated.compose.isdp
import com.appdimens.games.logarithmic.compose.logsdp
import com.appdimens.games.percent.compose.psdp
import com.appdimens.games.perimeter.compose.prsdp
import com.appdimens.games.power.compose.pwsdp
import com.appdimens.games.resize.DimenGameResize
import com.appdimens.games.resize.ResizeMath
import com.appdimens.games.units.PhysicalUnits
import com.appdimens.games.world.Vec2
import com.appdimens.games.world.ViewportMode
import com.appdimens.games.world.ViewportTransform
import kotlin.math.roundToInt

/** One page per feature. The instrumented test opens each of them, so a new page is tested without more code. */
enum class ShowcasePage(val title: String) {
    STRATEGIES("Strategies"), CUSTOM("Custom"), RESIZE("Resize"), UNITS("Units"), TEXT("Text"), SCREEN("Screen")
}

/** Everything the libraries calculate, on the window you have now. Rotate, split the screen or change the font size. */
class ShowcaseActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        enableEdgeToEdge()
        super.onCreate(savedInstanceState)
        val first = ShowcasePage.entries.firstOrNull { it.name == intent.getStringExtra(PAGE) } ?: ShowcasePage.STRATEGIES
        setContent {
            var page by rememberSaveable { mutableStateOf(first) }
            // The provider follows rotation, split screen, density and font scale, and recomposes what depends on them.
            AppDimensProvider {
                Column(Modifier.fillMaxSize().background(Palette.background).safeDrawingPadding()) {
                    Row(Modifier.horizontalScroll(rememberScrollState()).padding(8.sdp), Arrangement.spacedBy(6.sdp)) {
                        ShowcasePage.entries.forEach { Tab(it.title, it == page) { page = it } }
                    }
                    Column(
                        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(12.sdp),
                        Arrangement.spacedBy(10.sdp),
                    ) {
                        when (page) {
                            ShowcasePage.STRATEGIES -> StrategiesPage()
                            ShowcasePage.CUSTOM -> CustomPage()
                            ShowcasePage.RESIZE -> ResizePage()
                            ShowcasePage.UNITS -> UnitsPage()
                            ShowcasePage.TEXT -> TextPage()
                            ShowcasePage.SCREEN -> ScreenPage()
                        }
                    }
                }
            }
        }
    }

    companion object {
        const val PAGE = "page"
    }
}

internal object Palette {
    val background = Color(0xFF0D0F14)
    val card = Color(0xFF171B26)
    val accent = Color(0xFF00E5FF)
    val warm = Color(0xFFFFC400)
    val text = Color(0xFFE6EAF2)
    val muted = Color(0xFF9AA3B5)
}

@Composable
internal fun Tab(label: String, selected: Boolean, onClick: () -> Unit) = Box(
    Modifier.background(if (selected) Palette.accent else Palette.card).clickable(onClick = onClick)
        .padding(horizontal = 12.sdp, vertical = 10.sdp),
) { Text(label, color = if (selected) Color.Black else Palette.text, fontSize = 13.ssp) }

@Composable
private fun Heading(text: String) = Text(text, color = Palette.warm, fontSize = 16.ssp, fontWeight = FontWeight.Bold)

@Composable
private fun Note(text: String) = Text(text, color = Palette.muted, fontSize = 12.ssp)

@Composable
private fun Mono(text: String) = Text(text, color = Palette.text, fontSize = 12.ssp, fontFamily = FontFamily.Monospace)

/** A bar of the given size with its name, code and value. */
@Composable
private fun Bar(name: String, code: String, size: Dp) {
    val px = with(LocalDensity.current) { size.toPx() }
    Column {
        Row {
            Text(name, Modifier.weight(1f), color = Palette.text, fontSize = 13.ssp)
            Mono("$code = ${"%.1f".format(size.value)} dp, ${px.roundToInt()} px")
        }
        Box(Modifier.height(10.sdp).width(size).background(Palette.accent))
    }
}

@Composable
private fun StrategiesPage() {
    Heading("The same 100 units in every strategy")
    Note("Scaled follows the smallest width. The others grow more slowly, follow another axis or have limits.")
    val v = 100f
    Bar("Scaled", "100.sdp", v.sdp)
    Bar("Scaled + aspect ratio", "100.sdpa", v.sdpa)
    Bar("Scaled, split screen ignored", "100.sdpi", v.sdpi)
    Bar("Scaled by height", "100.hdp", v.hdp)
    Bar("Scaled by width", "100.wdp", v.wdp)
    Bar("Auto", "100f.asdp", v.asdp)
    Bar("Density", "100f.dsdp", v.dsdp)
    Bar("Diagonal", "100f.dgsdp", v.dgsdp)
    Bar("Fill", "100f.flsdp", v.flsdp)
    Bar("Fit", "100f.ftsdp", v.ftsdp)
    Bar("Fluid", "100f.fsdp", v.fsdp)
    Bar("Interpolated", "100f.isdp", v.isdp)
    Bar("Logarithmic", "100f.logsdp", v.logsdp)
    Bar("Percent", "100f.psdp", v.psdp)
    Bar("Perimeter", "100f.prsdp", v.prsdp)
    Bar("Power", "100f.pwsdp", v.pwsdp)
    Bar("Custom", "100.cdp(GameHud)", v.cdp(CustomPresets.GAME_HUD))
    Bar("Plain dp, for comparison", "100.dp", 100.dp)
}

/** Declared once, in code. */
private val ArcadeHud: ScalingStrategy = scalingStrategy("arcadeHud") {
    reference(width = 360, height = 640)
    curve = power(0.8f)
    clamp(min = 0.85, max = 1.6)
    clampFontScale(1.3f)
    on(DeviceClass.TV, name = "tv") { multiply(1.5f) }
    landscape { multiply(0.9f) }
}

@Composable
private fun CustomPage() {
    val context = LocalContext.current
    Heading("In code")
    Mono("scalingStrategy(\"arcadeHud\") {\n  reference(360, 640)\n  curve = power(0.8f)\n  clamp(0.85, 1.6)\n  on(DeviceClass.TV) { multiply(1.5f) }\n  landscape { multiply(0.9f) }\n}")
    Bar("arcadeHud", "100.cdp(ArcadeHud)", 100.cdp(ArcadeHud))
    Mono(ArcadeHud.explainCurrent())

    Heading("In a formula")
    Bar("formula", "100.cdp(\"base * pow(sw / 360, 0.8)\")", 100.cdp("base * pow(sw / 360, 0.8)"))

    Heading("In JSON: edit it and apply")
    val original = remember { context.assets.open("strategies.json").bufferedReader().use { it.readText() } }
    var json by rememberSaveable { mutableStateOf(original) }
    var loaded by remember { mutableStateOf(ScalingStrategyJson.decode(original).strategies) }
    var error by remember { mutableStateOf<String?>(null) }
    loaded.values.forEach { Bar(it.id, "100.cdp(${it.id})", 100.cdp(it)) }
    Button(onClick = {
        // loadJson also registers them, so that any screen can ask for ScalingStrategies.getOrThrow("brand").
        try { loaded = ScalingStrategies.loadJson(json); error = null } catch (e: IllegalArgumentException) { error = e.message }
    }) { Text("Apply") }
    error?.let { Text(it, color = Color(0xFFFF6E6E), fontSize = 12.ssp) }
    OutlinedTextField(
        json, { json = it }, Modifier.fillMaxWidth(),
        textStyle = TextStyle(color = Palette.text, fontSize = 12.sp, fontFamily = FontFamily.Monospace),
    )

    Heading("Presets")
    CustomPresets.all.forEach { Bar(it.id, "100.cdp(…)", 100.cdp(it)) }
}

@Composable
private fun ResizePage() {
    var share by rememberSaveable { mutableFloatStateOf(0.7f) }
    val density = LocalDensity.current
    val metrics = LocalDimenMetrics.current
    val boxW = (metrics.screenWidthDp - 60) * share
    val boxH = 120f
    val boxWpx = boxW * density.density
    val boxHpx = boxH * density.density
    Heading("Largest size that fits")
    Note("Drag to change the box. Icon, text and grid take the largest step that fits, by binary search.")
    Slider(share, { share = it }, valueRange = 0.2f..1f)

    val side = DimenGameResize.fittingSquareSidePx(null, boxWpx, boxHpx, paddingPx = 8 * density.density, minDp = 16f, maxDp = 160f)
    Box(Modifier.size(boxW.dp, boxH.dp).border(1.dp, Palette.muted), Alignment.Center) {
        Box(Modifier.size((side / density.density).dp).background(Palette.accent))
    }
    Mono("fittingSquareSidePx(…) = ${side.roundToInt()} px")

    val measurer = rememberTextMeasurer()
    val phrase = "GAME OVER"
    val steps = ResizeMath.buildResizeStepsPx(10f, 96f, 1f)
    val textSp = ResizeMath.findLargestFittingResizePx(steps) {
        val r = measurer.measure(phrase, TextStyle(fontSize = it.sp, fontWeight = FontWeight.Black), softWrap = false, maxLines = 1).size
        r.width <= boxWpx && r.height <= boxHpx
    }
    Box(Modifier.size(boxW.dp, boxH.dp).border(1.dp, Palette.muted), Alignment.Center) {
        Text(phrase, color = Palette.warm, fontSize = textSp.sp, fontWeight = FontWeight.Black, softWrap = false, maxLines = 1)
    }
    Mono("largest text = ${textSp.roundToInt()} sp (font scale ${"%.2f".format(density.fontScale)} included)")

    val slots = 5
    val slot = DimenGameResize.fittingWidthPx(null, boxWpx / slots, paddingHorizontalPx = 2 * density.density, minDp = 8f, maxDp = 96f)
    Row(Modifier.width(boxW.dp).border(1.dp, Palette.muted), Arrangement.SpaceEvenly) {
        repeat(slots) { Box(Modifier.padding(vertical = 4.dp).size((slot / density.density).dp).background(Palette.card).border(1.dp, Palette.accent)) }
    }
    Mono("inventory of $slots: ${slot.roundToInt()} px each")
}

@Composable
private fun UnitsPage() {
    val metrics = LocalDimenMetrics.current
    val display: DisplayMetrics = LocalContext.current.resources.displayMetrics
    Heading("Physical sizes")
    Note("Hold a ruler to the screen. The first bar uses the nominal density, the second the density that the maker declares (xdpi), which is closer to the real one.")
    listOf("10 mm" to 10f, "25.4 mm = 1 inch" to 25.4f, "5 cm" to 50f).forEach { (name, mm) ->
        Bar("$name, nominal", "mmToDp(${"%.1f".format(mm)})", PhysicalUnits.mmToDp(mm, metrics).dp)
        Bar("$name, xdpi", "mmToDp(…, xdpi)", PhysicalUnits.mmToDp(mm, metrics, display.xdpi).dp)
    }
    Mono("1 cm = ${"%.1f".format(PhysicalUnits.cmToPx(1f, metrics, display.xdpi))} px   1 in = ${"%.1f".format(PhysicalUnits.inchToPx(1f, metrics, display.xdpi))} px")
    Heading("A thumb is about 9 mm wide")
    Note("The smallest comfortable touch target, whatever the density:")
    Box(Modifier.size(PhysicalUnits.mmToDp(9f, metrics, display.xdpi).dp).background(Palette.warm))
}

@Composable
private fun TextPage() {
    val real = LocalDensity.current
    val metrics = LocalDimenMetrics.current
    Heading("Text and the font size of the system")
    Note("The slider simulates the setting in Settings > Display. It is now ${"%.2f".format(real.fontScale)}.")
    var scale by rememberSaveable { mutableFloatStateOf(real.fontScale) }
    Slider(scale, { scale = it }, valueRange = 0.85f..2f)
    Mono("font scale ${"%.2f".format(scale)}")
    val simulated = remember(metrics, scale) {
        GameMetrics(
            metrics.screenWidthDp, metrics.screenHeightDp, metrics.smallestScreenWidthDp, metrics.densityDpi,
            scale.toRawBits(), metrics.uiMode, metrics.isFullscreen,
        )
    }
    CompositionLocalProvider(LocalDensity provides Density(real.density, scale), LocalDimenMetrics provides simulated) {
        Text("16.ssp grows with the screen and the setting", color = Palette.text, fontSize = 16.ssp)
        Text("16.sspi ignores split screen", color = Palette.text, fontSize = 16.sspi)
        Text("16.csp(READABLE_TEXT) stops at 1.3×", color = Palette.text, fontSize = 16.csp(CustomPresets.READABLE_TEXT))
        Text("16.csp(GAME_HUD) ignores the setting", color = Palette.text, fontSize = 16.csp(CustomPresets.GAME_HUD))
        val fixed = with(LocalDensity.current) { 16.semPx.toSp() }
        Text("16.semPx: fixed, for text drawn by a renderer", color = Palette.text, fontSize = fixed)
    }
}

@Composable
private fun ScreenPage() {
    val m = LocalDimenMetrics.current
    val activity = LocalContext.current as ComponentActivity
    Heading("This window")
    val landscape = m.screenWidthDp > m.screenHeightDp
    Mono(
        "window    ${m.screenWidthDp} × ${m.screenHeightDp} dp (${if (landscape) "landscape" else "portrait"})\n" +
            "smallest  ${m.smallestScreenWidthDp} dp\ndensity   ${"%.2f".format(m.density)}\nfont      ${"%.2f".format(m.fontScale)}\n" +
            "mode      ${m.uiMode}, ${m.deviceType}\nfull      ${m.isFullscreen}\nscale     ${"%.3f".format(m.scale)}",
    )
    Button(onClick = {
        activity.requestedOrientation =
            if (landscape) ActivityInfo.SCREEN_ORIENTATION_PORTRAIT else ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
    }) { Text("Rotate") }
    val rotated = 60.sdpRotate(activity, 120, Orientation.LANDSCAPE) / m.density
    Bar("60, or 120 in landscape", "60.sdpRotate(…, 120, LANDSCAPE)", rotated.dp)

    Heading("A 16:9 world in this window")
    Note("Yellow is the design area of 1280 × 720, blue the window.")
    listOf(ViewportMode.FIT_ALL, ViewportMode.CROP, ViewportMode.FIT_WIDTH, ViewportMode.FIT_HEIGHT, ViewportMode.STRETCH).forEach { mode ->
        val t = ViewportTransform.of(1280f, 720f, m, mode)
        Row(verticalAlignment = Alignment.CenterVertically) {
            Canvas(Modifier.size(96.sdp, 96.sdp)) {
                val k = size.minDimension * 0.6f / maxOf(m.screenWidthDp, m.screenHeightDp)
                val window = Size(m.screenWidthDp * k, m.screenHeightDp * k)
                val at = Offset((size.width - window.width) / 2, (size.height - window.height) / 2)
                val a = t.apply(Vec2(0f, 0f))
                val b = t.apply(Vec2(1280f, 720f))
                drawRect(Palette.accent.copy(alpha = 0.35f), at, window)
                clipRect { drawRect(Palette.warm, at + Offset(a.x * k, a.y * k), Size((b.x - a.x) * k, (b.y - a.y) * k), style = Stroke(3f)) }
            }
            Spacer(Modifier.width(8.sdp))
            Mono("$mode\nscale ${"%.3f".format(t.scaleX)} × ${"%.3f".format(t.scaleY)}\nat ${t.offsetX.roundToInt()}, ${t.offsetY.roundToInt()} dp")
        }
    }
}
