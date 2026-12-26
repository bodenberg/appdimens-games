using UnityEditor;

/// <summary>The governor reads the GPU time, which Unity measures only with Player Settings > Frame Timing Stats on.</summary>
[InitializeOnLoad]
static class EnableFrameTiming
{
    static EnableFrameTiming() { if (!PlayerSettings.enableFrameTimingStats) PlayerSettings.enableFrameTimingStats = true; }
}
