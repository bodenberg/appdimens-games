// Upscaler presets → render scale for URP/HDRP/Built-in, without a hard SRP dependency; device description; camera jitter.
using System.Reflection;
using UnityEngine;
using UnityEngine.Rendering;

namespace AppDimens.Games.Unity
{
    public static class AppDimensUpscaling
    {
        /// <summary>Per-axis render scale for a vendor preset (DLSS Quality = 0.667, FSR Performance = 0.5…).</summary>
        public static float RenderScale(Upscaler upscaler, UpscaleQuality quality) { return 1f / Upscaling.Ratio(upscaler, quality); }

        /// <summary>Sets URP's renderScale (or any pipeline asset exposing a float `renderScale`). Returns false if unsupported.</summary>
        public static bool ApplyToPipeline(Upscaler upscaler, UpscaleQuality quality)
        {
            var asset = GraphicsSettings.currentRenderPipeline;
            if (asset == null) return false;
            var p = asset.GetType().GetProperty("renderScale", BindingFlags.Public | BindingFlags.Instance);
            if (p == null || !p.CanWrite || p.PropertyType != typeof(float)) return false;
            p.SetValue(asset, RenderScale(upscaler, quality), null);
            return true;
        }

        /// <summary>Texture mip bias your materials/samplers should use at this scale (log2(render/display) − 1 for temporal upscalers).</summary>
        public static float MipBias(Upscaler upscaler, int renderWidth, int displayWidth) { return Upscaling.MipBias(upscaler, renderWidth, displayWidth); }

        /// <summary>
        /// Describes this device for <see cref="GraphicsPicker"/>. Pass GraphicsPicker.Bit(...) of the upscalers and frame
        /// generators whose packages your project has and whose own runtime check passed.
        /// </summary>
        public static GraphicsDevice Device(uint upscalers, uint frameGenerators, bool motionVectors)
        {
            var d = new GraphicsDevice { Upscalers = upscalers, FrameGenerators = frameGenerators, MotionVectors = motionVectors };
            d.Vendor = GraphicsPicker.VendorFromId((uint)SystemInfo.graphicsDeviceVendorID);
            if (d.Vendor == GpuVendor.Unknown) d.Vendor = GraphicsPicker.VendorFromName(SystemInfo.graphicsDeviceName + " " + SystemInfo.graphicsDeviceVendor);
            d.LowPower = SystemInfo.deviceType == DeviceType.Handheld;
            switch (SystemInfo.graphicsDeviceType)
            {
                case GraphicsDeviceType.Direct3D11: d.Api = GraphicsApi.D3D11; break;
                case GraphicsDeviceType.Direct3D12: d.Api = GraphicsApi.D3D12; break;
                case GraphicsDeviceType.Vulkan: d.Api = GraphicsApi.Vulkan; break;
                case GraphicsDeviceType.Metal: d.Api = GraphicsApi.Metal; break;
                case GraphicsDeviceType.OpenGLES3: d.Api = Application.platform == RuntimePlatform.WebGLPlayer ? GraphicsApi.WebGL : GraphicsApi.OpenGLES; break;
                default: d.Api = SystemInfo.graphicsDeviceType.ToString() == "WebGPU" ? GraphicsApi.WebGPU : GraphicsApi.OpenGL; break;
            }
            return d;
        }

        /// <summary>Refresh rate of the screen in Hz; 60 when the platform does not say.</summary>
        public static float RefreshRate()
        {
#if UNITY_2022_2_OR_NEWER
            float hz = (float)Screen.currentResolution.refreshRateRatio.value;
#else
            float hz = Screen.currentResolution.refreshRate;
#endif
            return hz > 0 ? hz : 60f;
        }

        /// <summary>
        /// Jitters a camera for a temporal upscaler you call yourself, and returns what to pass to it. Unity's own
        /// upscalers (STP, FSR, DLSS in URP/HDRP) jitter the camera on their own: do not use both. Undo with ResetProjectionMatrix().
        /// </summary>
        public static Jitter JitterCamera(Camera camera, uint frame, int renderWidth, int renderHeight, int displayWidth)
        {
            Jitter j = Upscaling.JitterFor(frame, renderWidth, renderHeight, displayWidth);
            camera.ResetProjectionMatrix();
            Matrix4x4 p = camera.projectionMatrix;
            camera.nonJitteredProjectionMatrix = p;
            // camera.projectionMatrix has the OpenGL form (+Y up) on every platform; Unity converts it later.
            for (int c = 0; c < 4; c++) { p[0, c] += j.ClipX * p[3, c]; p[1, c] += j.ClipY * p[3, c]; }
            camera.projectionMatrix = p;
            camera.useJitteredProjectionMatrixForTransparentRendering = true;
            return j;
        }
    }
}
