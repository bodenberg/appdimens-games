// GPU time and device temperature → dynamic resolution and frame rate that divides the refresh rate evenly.
// Cameras need allowDynamicResolution = true, and Player Settings > Frame Timing Stats must be on.
using System;
using UnityEngine;

namespace AppDimens.Games.Unity
{
    /// <summary>Use this instead of <see cref="AppDimensDynamicResolution"/> on phones and handhelds: it also reacts to heat.</summary>
    [AddComponentMenu("AppDimens/AppDimens Frame Governor")]
    [DisallowMultipleComponent]
    public sealed class AppDimensFrameGovernor : MonoBehaviour
    {
        [Tooltip("0 = the refresh rate of the screen")] public float targetFps = 60f;
        public float minFps = 30f;
        [Range(0.25f, 1f)] public float minScale = 0.5f;
        [Range(0.25f, 1f)] public float maxScale = 1f;

        readonly FrameTiming[] _timings = new FrameTiming[1];
        FrameGovernor _governor;
        float _refresh, _fps, _scale = 1f, _nextThermal;

        public FrameGovernor Governor { get { return _governor; } }

        void OnEnable() { _refresh = 0; }
        void OnDisable() { ScalableBufferManager.ResizeBuffers(1f, 1f); _scale = 1f; }

        void Update()
        {
            float refresh = AppDimensUpscaling.RefreshRate();
            if (_governor == null || refresh != _refresh)
            {
                _refresh = refresh; _fps = 0;
                _governor = new FrameGovernor(refresh, targetFps, minFps, minScale, maxScale);
            }
            if (Time.realtimeSinceStartup >= _nextThermal)
            {
                _nextThermal = Time.realtimeSinceStartup + 10.5f; // Android answers NaN when asked more than once every 10 s
                _governor.UpdateThermal(ThermalHeadroom());
            }
            FrameTimingManager.CaptureFrameTimings();
            float gpu = FrameTimingManager.GetLatestTimings(1, _timings) > 0 ? (float)_timings[0].gpuFrameTime : 0f;
            float scale = _governor.Update(gpu);
            if (scale != _scale) { _scale = scale; ScalableBufferManager.ResizeBuffers(scale, scale); }
            if (_governor.Fps != _fps)
            {
                _fps = _governor.Fps;
                // Phones follow targetFrameRate; computers follow vSyncCount, which allows 1 to 4 refreshes per frame.
                QualitySettings.vSyncCount = Math.Max(1, Math.Min(4, (int)Math.Round(refresh / _fps)));
                Application.targetFrameRate = (int)Math.Round(_fps);
            }
        }

        /// <summary>0 = cool, 1 = the device throttles, NaN = unknown. Android 11 and later only.</summary>
        static float ThermalHeadroom()
        {
#if UNITY_ANDROID && !UNITY_EDITOR
            try
            {
                using (var version = new AndroidJavaClass("android.os.Build$VERSION"))
                    if (version.GetStatic<int>("SDK_INT") < 30) return float.NaN;
                using (var player = new AndroidJavaClass("com.unity3d.player.UnityPlayer"))
                using (var activity = player.GetStatic<AndroidJavaObject>("currentActivity"))
                using (var power = activity.Call<AndroidJavaObject>("getSystemService", "power"))
                    return power.Call<float>("getThermalHeadroom", 10);
            }
            catch (AndroidJavaException) { return float.NaN; }
#else
            return float.NaN;
#endif
        }
    }
}
