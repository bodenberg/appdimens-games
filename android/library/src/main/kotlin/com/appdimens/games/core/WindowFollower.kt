package com.appdimens.games.core

import android.app.Activity
import android.app.Application
import android.content.ComponentCallbacks
import android.content.res.Configuration
import android.os.Bundle
import android.view.View

/**
 * [EN] Keeps [GameScreen] equal to the window of one activity. Three sources, because none sees everything: the layout of
 * the window (resize, rotation, folding), the configuration (font size and density, which may not change the layout), and
 * the return to the activity (another one was in front). Ends by itself when the activity is destroyed.
 *
 * [PT] Mantém [GameScreen] igual à janela de uma activity. São três fontes, porque nenhuma vê tudo: o layout da janela
 * (redimensionar, girar, dobrar), a configuração (tamanho da fonte e densidade, que podem não mudar o layout) e a volta
 * para a activity (outra estava na frente). Termina sozinho quando a activity é destruída.
 */
internal class WindowFollower(private val activity: Activity) :
    View.OnLayoutChangeListener, ComponentCallbacks, Application.ActivityLifecycleCallbacks {

    private val window: View = activity.window.decorView
    private val application: Application = activity.application
    private val refresh = Runnable { publish() }
    private var stopped = false

    fun start() {
        publish()
        window.addOnLayoutChangeListener(this)
        application.registerComponentCallbacks(this)
        application.registerActivityLifecycleCallbacks(this)
    }

    fun stop() {
        if (stopped) return
        stopped = true
        window.removeOnLayoutChangeListener(this)
        window.removeCallbacks(refresh)
        application.unregisterComponentCallbacks(this)
        application.unregisterActivityLifecycleCallbacks(this)
    }

    private fun publish() {
        if (stopped) return
        val now = GameScreen.read(activity, fullscreen = !activity.isInMultiWindowMode)
        if (!now.sameWindow(GameScreen.metrics())) GameScreen.update(now)
    }

    override fun onLayoutChange(
        v: View, left: Int, top: Int, right: Int, bottom: Int,
        oldLeft: Int, oldTop: Int, oldRight: Int, oldBottom: Int
    ) = publish()

    // The application hears it before the activity has its new resources.
    override fun onConfigurationChanged(newConfig: Configuration) { window.post(refresh) }

    override fun onActivityResumed(a: Activity) { if (a === activity) publish() }
    override fun onActivityDestroyed(a: Activity) { if (a === activity) stop() }

    @Deprecated("Deprecated in Java")
    override fun onLowMemory() = Unit
    override fun onActivityCreated(a: Activity, state: Bundle?) = Unit
    override fun onActivityStarted(a: Activity) = Unit
    override fun onActivityPaused(a: Activity) = Unit
    override fun onActivityStopped(a: Activity) = Unit
    override fun onActivitySaveInstanceState(a: Activity, state: Bundle) = Unit
}

/** The same window: publishing it again would only run the listeners for nothing. */
internal fun GameMetrics.sameWindow(other: GameMetrics): Boolean =
    screenWidthDp == other.screenWidthDp && screenHeightDp == other.screenHeightDp &&
        smallestScreenWidthDp == other.smallestScreenWidthDp && densityDpi == other.densityDpi &&
        fontScaleBits == other.fontScaleBits && uiMode == other.uiMode && isFullscreen == other.isFullscreen
