package com.example.appdimens.games.sample

import android.opengl.GLSurfaceView
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.viewinterop.AndroidView
import com.appdimens.games.compose.AppDimensProvider
import com.appdimens.games.compose.sdp
import com.appdimens.games.compose.ssp
import com.appdimens.games.graphics.UpscaleQuality
import com.appdimens.games.graphics.Upscaler
import kotlinx.coroutines.delay

/**
 * A 3D scene drawn at a lower resolution, upscaled, with generated frames in between and a governor that follows the GPU
 * time and the temperature. The buttons are the HUD: Compose draws them over the game at the full resolution.
 */
class UpscalingActivity : ComponentActivity() {
    internal lateinit var renderer: UpscalingRenderer
        private set
    private lateinit var view: GLSurfaceView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        @Suppress("DEPRECATION")
        val hz = (if (Build.VERSION.SDK_INT >= 30) display else windowManager.defaultDisplay)?.refreshRate ?: 60f
        renderer = UpscalingRenderer(this, hz)
        view = GLSurfaceView(this).apply {
            setEGLContextClientVersion(3)
            setRenderer(renderer)
        }
        setContent {
            AppDimensProvider {
                Box(Modifier.fillMaxSize()) {
                    AndroidView({ view }, Modifier.fillMaxSize())
                    Hud(renderer)
                }
            }
        }
    }

    override fun onResume() { super.onResume(); view.onResume() }
    override fun onPause() { super.onPause(); view.onPause() }
}

@Composable
private fun Hud(renderer: UpscalingRenderer) {
    var options by remember { mutableStateOf(renderer.options) }
    var status by remember { mutableStateOf("") }
    LaunchedEffect(Unit) { while (true) { status = renderer.status; delay(250) } }
    fun change(o: UpscalingOptions) { options = o; renderer.options = o }

    Column(Modifier.fillMaxSize().safeDrawingPadding().padding(8.sdp), Arrangement.SpaceBetween, Alignment.Start) {
        Text(
            status, Modifier.background(Palette.background.copy(alpha = 0.7f)).padding(8.sdp),
            color = Palette.text, fontSize = 12.ssp, fontFamily = FontFamily.Monospace,
        )
        Column(verticalArrangement = Arrangement.spacedBy(6.sdp)) {
            Choices(UpscalingMode.entries, options.mode, { it.label }) { change(options.copy(mode = it)) }
            if (options.mode.upscaler != Upscaler.NONE) {
                Choices(listOf(UpscaleQuality.QUALITY, UpscaleQuality.BALANCED, UpscaleQuality.PERFORMANCE), options.quality, { it.name.lowercase() }) {
                    change(options.copy(quality = it))
                }
            }
            Row(Modifier.horizontalScroll(rememberScrollState()), Arrangement.spacedBy(6.sdp)) {
                Tab("generate frames", options.frameGeneration) { change(options.copy(frameGeneration = !options.frameGeneration)) }
                Tab("governor", options.governor) { change(options.copy(governor = !options.governor)) }
            }
        }
    }
}

@Composable
private fun <T> Choices(all: List<T>, selected: T, name: (T) -> String, onSelect: (T) -> Unit) =
    Row(Modifier.horizontalScroll(rememberScrollState()), Arrangement.spacedBy(6.sdp)) {
        all.forEach { Tab(name(it), it == selected) { onSelect(it) } }
    }
