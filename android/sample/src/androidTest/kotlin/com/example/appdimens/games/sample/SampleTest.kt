package com.example.appdimens.games.sample

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.content.pm.ActivityInfo
import android.graphics.Bitmap
import android.os.ParcelFileDescriptor
import androidx.test.core.app.ActivityScenario
import androidx.test.core.app.ApplicationProvider
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import com.appdimens.games.core.GameMetrics
import com.appdimens.games.core.GameScreen
import com.appdimens.games.graphics.UpscaleQuality
import java.io.File
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

/** Opens every screen, turns the phone, tries every upscaling mode and saves a picture of each. */
@RunWith(AndroidJUnit4::class)
class SampleTest {
    private val context = ApplicationProvider.getApplicationContext<Context>()
    private val instrumentation = InstrumentationRegistry.getInstrumentation()

    private inline fun <reified A : Activity> open(page: String? = null): ActivityScenario<A> =
        ActivityScenario.launch(Intent(context, A::class.java).apply { if (page != null) putExtra(ShowcaseActivity.PAGE, page) })

    /** Takes a picture of the screen, checks that something was drawn and hands the file to Gradle. */
    private fun picture(name: String): Bitmap {
        val shot = instrumentation.uiAutomation.takeScreenshot()
        assertNotNull("no picture of $name", shot)
        val b = shot.copy(Bitmap.Config.ARGB_8888, false)
        InstrumentationRegistry.getArguments().getString("additionalTestOutputDir")?.let { dir ->
            File(dir).mkdirs()
            File(dir, "$name.png").outputStream().use { b.compress(Bitmap.CompressFormat.PNG, 100, it) }
        }
        val colours = HashSet<Int>()
        for (y in b.height / 8 until b.height * 7 / 8 step 7) for (x in 0 until b.width step 7) colours += b.getPixel(x, y)
        assertTrue("$name is almost empty: ${colours.size} colours", colours.size > 3)
        return b
    }

    private fun waitFor(what: String, seconds: Int = 30, condition: () -> Boolean) {
        val end = System.nanoTime() + seconds * 1_000_000_000L
        while (!condition()) {
            assertTrue("timeout: $what", System.nanoTime() < end)
            Thread.sleep(50)
        }
    }

    private fun settle() { instrumentation.waitForIdleSync(); Thread.sleep(1200) }

    @Test fun menuAndGames() {
        open<MainActivity>().use { settle(); picture("menu") }
        open<ComposeGameActivity>().use { settle(); picture("game-compose") }
        open<GlGameActivity>().use { settle(); picture("game-opengl") }
        open<SurfaceGameActivity>().use { settle() }
    }

    @Test fun everyPageInBothOrientations() {
        for (page in ShowcasePage.entries) open<ShowcaseActivity>(page.name).use { scenario ->
            settle()
            val name = page.name.lowercase()
            picture("$name-portrait")
            assertTrue(GameScreen.metrics().screenHeightDp > GameScreen.metrics().screenWidthDp)
            scenario.onActivity { it.requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE }
            waitFor("$page in landscape") { GameScreen.metrics().screenWidthDp > GameScreen.metrics().screenHeightDp }
            settle()
            picture("$name-landscape")
        }
    }

    private fun shell(command: String) =
        ParcelFileDescriptor.AutoCloseInputStream(instrumentation.uiAutomation.executeShellCommand(command))
            .bufferedReader().use { it.readText() }

    /** `GameScreen.follow`: the game never says the size of its window. */
    @Test fun theGameFollowsItsWindow() {
        GameScreen.update(GameMetrics.of(1, 1))
        open<GlGameActivity>().use { scenario ->
            waitFor("the first window") { GameScreen.metrics().run { screenWidthDp > 1 && screenHeightDp > screenWidthDp } }
            scenario.onActivity { it.requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE }
            waitFor("landscape") { GameScreen.metrics().run { screenWidthDp > screenHeightDp } }
            val density = GameScreen.metrics().densityDpi
            try {
                shell("wm density ${density + 60}") // the activity stays, with other resources
                waitFor("the display size of the settings") { GameScreen.metrics().densityDpi == density + 60 }
                shell("settings put system font_scale 1.3")
                waitFor("the text size of the settings") { GameScreen.metrics().fontScale == 1.3f }
            } finally {
                shell("settings put system font_scale 1.0")
                shell("wm density reset")
            }
            waitFor("the settings back") { GameScreen.metrics().run { densityDpi == density && fontScale == 1f } }
        }
        var changes = 0
        val stop = GameScreen.addListener { changes++ }
        shell("settings put system font_scale 1.3")
        settle()
        shell("settings put system font_scale 1.0")
        settle()
        stop()
        assertEquals("a destroyed activity is not followed", 0, changes)
    }

    @Test fun everyUpscalingMode() {
        open<UpscalingActivity>().use { scenario ->
            lateinit var renderer: UpscalingRenderer
            scenario.onActivity { renderer = it.renderer }
            for (mode in UpscalingMode.entries) {
                renderer.options = UpscalingOptions(mode, UpscaleQuality.PERFORMANCE)
                val shown = renderer.presented
                val generated = renderer.generated
                waitFor("20 images of $mode", 60) { renderer.presented >= shown + 20 }
                assertEquals("GL error in $mode", 0, renderer.glError)
                Thread.sleep(700)
                picture("upscaling-${mode.name.lowercase()}")
                assertTrue("$mode reports its sizes: ${renderer.status}", renderer.status.contains("→"))
                println("AppDimens $mode: ${renderer.status} generated=${renderer.generated - generated}")
            }
        }
    }
}
