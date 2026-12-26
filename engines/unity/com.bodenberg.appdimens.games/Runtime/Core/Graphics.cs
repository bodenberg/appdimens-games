// AppDimens Games for .NET — port of native/include/appdimens/graphics.h (identical results): which upscaler and frame
// generator to use, frame generation plan, pacing, temperature and dynamic resolution, and the shader parameters.
using System;

namespace AppDimens.Games
{
    public enum GpuVendor { Unknown = 0, Amd, Nvidia, Intel, Qualcomm, Arm, Apple, Imagination, Samsung }

    /// <summary>Frame generators. BuiltIn is native/shaders/src/interpolate.frag, which runs on any GPU.</summary>
    public enum FrameGenerator { None = 0, Fsr, Dlss, Xess, MetalFx, AdrenoNeuralFusion, ArmNfru, BuiltIn }

    /// <summary>What the game ships and the device can run.</summary>
    public struct GraphicsDevice
    {
        public GpuVendor Vendor; public GraphicsApi Api;
        /// <summary>GraphicsPicker.Bit(...) of every upscaler / generator the game ships AND whose runtime check passed.</summary>
        public uint Upscalers, FrameGenerators;
        /// <summary>The renderer writes motion vectors and depth (needed by everything temporal).</summary>
        public bool MotionVectors;
        /// <summary>Phones, tablets and handhelds: prefers techniques made for tile-based GPUs.</summary>
        public bool LowPower;
    }

    public static class GraphicsPicker
    {
        public static uint Bit(Upscaler u) { return 1u << (int)u; }
        public static uint Bit(FrameGenerator g) { return 1u << (int)g; }

        /// <summary>From VkPhysicalDeviceProperties.vendorID, DXGI VendorId or Unity's SystemInfo.graphicsDeviceVendorID.</summary>
        public static GpuVendor VendorFromId(uint id)
        {
            switch (id)
            {
                case 0x1002: case 0x1022: return GpuVendor.Amd;
                case 0x10DE: return GpuVendor.Nvidia;
                case 0x8086: return GpuVendor.Intel;
                case 0x5143: case 0x4D4F4351: return GpuVendor.Qualcomm;
                case 0x13B5: return GpuVendor.Arm;
                case 0x106B: return GpuVendor.Apple;
                case 0x1010: return GpuVendor.Imagination;
                case 0x144D: return GpuVendor.Samsung;
                default: return GpuVendor.Unknown;
            }
        }

        /// <summary>From GL_RENDERER / GL_VENDOR or Unity's SystemInfo.graphicsDeviceName.</summary>
        public static GpuVendor VendorFromName(string name)
        {
            if (name == null) return GpuVendor.Unknown;
            Func<string, bool> has = w => name.IndexOf(w, StringComparison.OrdinalIgnoreCase) >= 0;
            if (has("adreno") || has("qualcomm")) return GpuVendor.Qualcomm;
            if (has("xclipse") || has("samsung")) return GpuVendor.Samsung;
            if (has("mali") || has("immortalis")) return GpuVendor.Arm;
            if (has("powervr") || has("imagination")) return GpuVendor.Imagination;
            if (has("nvidia") || has("geforce") || has("tegra")) return GpuVendor.Nvidia;
            if (has("intel")) return GpuVendor.Intel;
            if (has("radeon") || has("amd ")) return GpuVendor.Amd;
            return has("apple") ? GpuVendor.Apple : GpuVendor.Unknown;
        }

        /// <summary>True when the technique can exist for this API at all; it does not replace the vendor's own check.</summary>
        public static bool Supports(Upscaler u, GraphicsApi a)
        {
            switch (u)
            {
                case Upscaler.Fsr2: case Upscaler.Fsr3: return a == GraphicsApi.D3D12 || a == GraphicsApi.Vulkan;
                case Upscaler.Dlss: case Upscaler.Xess: return a == GraphicsApi.D3D11 || a == GraphicsApi.D3D12 || a == GraphicsApi.Vulkan;
                case Upscaler.MetalFx: return a == GraphicsApi.Metal;
                case Upscaler.ArmAsr: return a == GraphicsApi.Vulkan || a == GraphicsApi.OpenGLES;
                case Upscaler.ArmNss: case Upscaler.AdrenoNeuralFusion: return a == GraphicsApi.Vulkan;
                default: return u >= Upscaler.None && u <= Upscaler.AdrenoNeuralFusion;
            }
        }
        public static bool Supports(FrameGenerator g, GraphicsApi a)
        {
            switch (g)
            {
                case FrameGenerator.None: case FrameGenerator.BuiltIn: return true;
                case FrameGenerator.Fsr: case FrameGenerator.Dlss: return a == GraphicsApi.D3D12 || a == GraphicsApi.Vulkan;
                case FrameGenerator.Xess: return a == GraphicsApi.D3D12;
                case FrameGenerator.MetalFx: return a == GraphicsApi.Metal;
                case FrameGenerator.AdrenoNeuralFusion: case FrameGenerator.ArmNfru: return a == GraphicsApi.Vulkan;
                default: return false;
            }
        }

        static readonly Upscaler[][] Own = {
            new Upscaler[0], new[] { Upscaler.Fsr3, Upscaler.Fsr2 }, new[] { Upscaler.Dlss }, new[] { Upscaler.Xess },
            new[] { Upscaler.AdrenoNeuralFusion, Upscaler.Sgsr2 }, new[] { Upscaler.ArmNss, Upscaler.ArmAsr }, new[] { Upscaler.MetalFx },
            new[] { Upscaler.ArmAsr, Upscaler.Sgsr2 }, new[] { Upscaler.ArmAsr, Upscaler.Sgsr2 } };
        static readonly Upscaler[] Desktop = { Upscaler.Pssr, Upscaler.Fsr3, Upscaler.Xess, Upscaler.Tsr, Upscaler.Fsr2, Upscaler.ArmAsr, Upscaler.Sgsr2, Upscaler.Fsr1, Upscaler.Sgsr };
        static readonly Upscaler[] Mobile = { Upscaler.ArmAsr, Upscaler.Sgsr2, Upscaler.Fsr3, Upscaler.Fsr2, Upscaler.Xess, Upscaler.Tsr, Upscaler.Sgsr, Upscaler.Fsr1 };

        /// <summary>Best available upscaler: the GPU maker's own first, then cross-vendor temporal ones, then spatial.</summary>
        public static Upscaler PickUpscaler(GraphicsDevice d)
        {
            int v = (int)d.Vendor;
            Upscaler u = First(Own[v >= 0 && v < Own.Length ? v : 0], d);
            return u != Upscaler.None ? u : First(d.LowPower ? Mobile : Desktop, d);
        }
        static Upscaler First(Upscaler[] list, GraphicsDevice d)
        {
            foreach (Upscaler u in list)
                if ((d.Upscalers & Bit(u)) != 0 && Supports(u, d.Api) && (d.MotionVectors || !Upscaling.IsTemporal(u))) return u;
            return Upscaler.None;
        }

        /// <summary>Best available frame generator. All of them need motion vectors.</summary>
        public static FrameGenerator PickFrameGenerator(GraphicsDevice d)
        {
            if (!d.MotionVectors) return FrameGenerator.None;
            Func<FrameGenerator, bool> can = g => (d.FrameGenerators & Bit(g)) != 0 && Supports(g, d.Api);
            if (d.Vendor == GpuVendor.Nvidia && can(FrameGenerator.Dlss)) return FrameGenerator.Dlss;
            if (d.Vendor == GpuVendor.Apple && can(FrameGenerator.MetalFx)) return FrameGenerator.MetalFx;
            if (d.Vendor == GpuVendor.Qualcomm && can(FrameGenerator.AdrenoNeuralFusion)) return FrameGenerator.AdrenoNeuralFusion;
            if (d.Vendor == GpuVendor.Arm && can(FrameGenerator.ArmNfru)) return FrameGenerator.ArmNfru;
            FrameGenerator a = d.Vendor == GpuVendor.Intel ? FrameGenerator.Xess : FrameGenerator.Fsr;
            FrameGenerator b = d.Vendor == GpuVendor.Intel ? FrameGenerator.Fsr : FrameGenerator.Xess;
            return can(a) ? a : can(b) ? b : can(FrameGenerator.BuiltIn) ? FrameGenerator.BuiltIn : FrameGenerator.None;
        }
    }

    /// <summary>Frame generation plan and pacing.</summary>
    public struct FramePlan
    {
        /// <summary>Frames shown per rendered frame; 1 = frame generation off.</summary>
        public int Multiplier;
        /// <summary>Cap the renderer at RenderFps; the screen shows DisplayFps.</summary>
        public float RenderFps, DisplayFps, PresentIntervalMs;
        /// <summary>Delay of the newest rendered frame, caused by waiting to interpolate.</summary>
        public float AddedLatencyMs;

        /// <summary>Highest rate ≤ achievableFps that divides the refresh rate evenly (120 Hz: 120, 60, 40, 30).</summary>
        public static float PacedFps(float refreshHz, float achievableFps, float minFps)
        {
            if (!(refreshHz > 0)) return achievableFps > 0 ? achievableFps : 0;
            float best = refreshHz;
            for (int n = 1; n <= 240; n++)
            {
                float f = refreshHz / n;
                if (n > 1 && f < minFps - 0.01f) break;
                best = f;
                if (f <= achievableFps * 1.005f) break;
            }
            return best;
        }

        /// <summary>Most frames shown per rendered frame. Ask the vendor's SDK for the exact limit of the GPU.</summary>
        public static int MaxMultiplier(FrameGenerator g)
        {
            switch (g)
            {
                case FrameGenerator.None: return 1;
                case FrameGenerator.Dlss: return 6;
                case FrameGenerator.Xess: case FrameGenerator.BuiltIn: return 4;
                default: return 2;
            }
        }

        /// <summary>
        /// renderFps is what the game sustains WITH the generator running. minRenderFps ≤ 0 means 40: below it interpolation
        /// shows too many artefacts and too much delay. The plan is off when it would not help.
        /// </summary>
        public static FramePlan Create(float renderFps, float refreshHz, int maxMultiplier, float minRenderFps = 0, bool vrr = false)
        {
            float floor = minRenderFps > 0 ? minRenderFps : 40f;
            if (!(renderFps > 0)) renderFps = 0;
            if (!(refreshHz > 0)) refreshHz = renderFps;
            var p = new FramePlan { Multiplier = 1, RenderFps = vrr ? Math.Min(renderFps, refreshHz) : PacedFps(refreshHz, renderFps, 1f) };
            for (int m = 2; m <= maxMultiplier; m++)
            {
                float r = Math.Min(renderFps, refreshHz / m);
                if (!vrr) r = PacedFps(refreshHz, r * m, 1f) / m;
                if (r < floor - 0.01f) continue;
                if (r * m > p.RenderFps * p.Multiplier * 1.01f) { p.Multiplier = m; p.RenderFps = r; }
            }
            p.DisplayFps = p.RenderFps * p.Multiplier;
            p.PresentIntervalMs = p.DisplayFps > 0 ? 1000f / p.DisplayFps : 0;
            p.AddedLatencyMs = p.PresentIntervalMs * (p.Multiplier - 1);
            return p;
        }

        /// <summary>Position in time of generated frame k (1 … Multiplier-1) between the previous (0) and current (1) rendered frame.</summary>
        public float Phase(int k) { return (float)k / Math.Max(Multiplier, 1); }
        /// <summary>When to present image k; the rendered one is k = Multiplier.</summary>
        public long PresentTimeNs(long anchorNs, int k) { return anchorNs + (long)((double)PresentIntervalMs * 1e6 * k + 0.5); }
        /// <summary>True after a camera cut, a resize or a hitch: show the rendered frame and reset the history.</summary>
        public static bool ShouldSkip(bool cameraCut, bool sizeChanged, float frameMs, float expectedMs)
        { return cameraCut || sizeChanged || (expectedMs > 0 && frameMs > expectedMs * 2.5f); }
    }

    /// <summary>GPU time and temperature → render scale and frame rate. Resolution reacts first; the rate only when it is not enough.</summary>
    public sealed class FrameGovernor
    {
        readonly DynamicResolution _dynres;
        readonly float _refreshHz, _targetFps, _minFps;
        int _starving, _comfortable;

        public FrameGovernor(float refreshHz, float targetFps, float minFps = 30f, float minScale = 0.5f, float maxScale = 1f)
        {
            _refreshHz = refreshHz > 0 ? refreshHz : 60f;
            _minFps = minFps > 0 ? minFps : 30f;
            _targetFps = FramePlan.PacedFps(_refreshHz, targetFps > 0 ? targetFps : _refreshHz, _minFps);
            Fps = _targetFps; Relief = 1f;
            _dynres = new DynamicResolution(1000f / Fps, minScale, maxScale);
        }

        /// <summary>Rate to run at now.</summary>
        public float Fps { get; private set; }
        public float Scale { get { return _dynres.Scale; } }
        /// <summary>Last valid headroom: 0 = cool, 1 = the device throttles.</summary>
        public float Thermal { get; private set; }
        /// <summary>1 = full budget; lower while the device is hot.</summary>
        public float Relief { get; private set; }

        /// <summary>Android: PowerManager.getThermalHeadroom(10), at most once every 10 seconds. NaN is ignored.</summary>
        public void UpdateThermal(float headroom)
        {
            if (!(headroom >= 0 && headroom < 100)) return;
            Thermal = headroom;
            Relief = headroom < 0.85f ? 1f : headroom < 1f ? 1f - (headroom - 0.85f) * 2f : 0.7f;
        }

        float NextRate(bool up)
        {
            float last = _refreshHz;
            for (int n = 1; n <= 240; n++)
            {
                float f = _refreshHz / n;
                if (f < _minFps - 0.01f) break;
                if (up) { if (f <= Fps * 1.005f) return last <= _targetFps * 1.005f ? last : Fps; last = f; }
                else if (f < Fps * 0.995f) return f;
            }
            return Fps;
        }
        void SetRate(float fps) { Fps = fps; _starving = 0; _comfortable = 0; }

        /// <summary>Feeds the GPU time of the last rendered frame; returns the per-axis render scale.</summary>
        public float Update(float gpuMs)
        {
            if (Thermal >= 1f && Fps >= _targetFps * 0.995f) SetRate(NextRate(false));
            _dynres.TargetMs = 1000f / Fps * Relief;
            float scale = _dynres.Update(gpuMs), avg = _dynres.AverageMs;
            if (!(avg > 0)) return scale;
            if (scale <= _dynres.MinScale + _dynres.Step * 0.5f && avg > _dynres.TargetMs)
            {
                _comfortable = 0;
                if (++_starving >= 30) SetRate(NextRate(false));
            }
            else
            {
                float up = NextRate(true), s = (_dynres.MinScale + (_dynres.MaxScale - _dynres.MinScale) * 0.25f) / scale;
                _starving = 0;
                if (up > Fps && Thermal < 0.85f && avg * s * s < 1000f / up * _dynres.Headroom)
                {
                    if (++_comfortable >= 240) SetRate(up);
                }
                else _comfortable = 0;
            }
            return scale;
        }
    }

    /// <summary>One description of a frame for every technique (adg_frame).</summary>
    public struct FrameInfo
    {
        public int RenderWidth, RenderHeight, DisplayWidth, DisplayHeight;
        public Jitter Jitter;
        /// <summary>Stored motion × this = UV units (+Y down) from the CURRENT to the PREVIOUS position.</summary>
        public float MotionToUvX, MotionToUvY;
        public float VerticalFovRad;
        public bool ReverseZ, Reset;
    }

    /// <summary>The 8 vec4 that the shaders in native/shaders take (uParam or push constants), 32 floats.</summary>
    public static class ShaderParameters
    {
        static void Set(float[] p, int row, float a, float b, float c, float d) { p[row * 4] = a; p[row * 4 + 1] = b; p[row * 4 + 2] = c; p[row * 4 + 3] = d; }
        static float TextureY(GraphicsApi api) { return Gfx.OriginBottomLeft(api) ? -1f : 1f; }

        /// <summary>fsr1_easu, sgsr1 and downscale. The image sits at the origin of a texture that may be larger.</summary>
        public static float[] Spatial(int renderW, int renderH, int texW, int texH, int outW, int outH)
        { var p = new float[32]; Set(p, 0, renderW, renderH, texW, texH); Set(p, 1, outW, outH, 0, 0); return p; }

        /// <summary>fsr1_rcas. 1 is the strongest, 0 the weakest.</summary>
        public static float[] Sharpen(int w, int h, float sharpness)
        {
            if (!(sharpness > 0)) sharpness = 0;
            if (sharpness > 1) sharpness = 1;
            var p = new float[32]; Set(p, 0, w, h, (float)Math.Pow(2, -2f * (1f - sharpness)), 0); return p;
        }

        /// <summary>sgsr2_convert and sgsr2_upscale. Pass null for reproject when motion vectors include the camera.</summary>
        public static float[] Temporal(FrameInfo f, GraphicsApi api, float[] reproject, bool still)
        {
            var p = new float[32];
            float ys = TextureY(api), scale = f.RenderWidth > 0 ? (float)f.DisplayWidth / f.RenderWidth : 1f;
            float area = scale * (f.RenderHeight > 0 ? (float)f.DisplayHeight / f.RenderHeight : 1f);
            float aspect = f.RenderHeight > 0 ? (float)f.RenderWidth / f.RenderHeight : 1f;
            for (int i = 0; i < 16; i++) p[i] = reproject != null ? reproject[i] : i % 5 == 0 ? 1f : 0f;
            Set(p, 4, f.RenderWidth, f.RenderHeight, f.DisplayWidth, f.DisplayHeight);
            Set(p, 5, f.Jitter.Px, f.Jitter.Py * ys, Math.Min(scale, 1.99f), area < 2.714f ? area * area * area : 20f);
            Set(p, 6, (float)Math.Tan(f.VerticalFovRad * 0.5f) * aspect, still ? 0.3f : 0, f.Reset ? 1 : 0, f.ReverseZ ? 1 : 0);
            Set(p, 7, f.MotionToUvX, f.MotionToUvY * ys, reproject != null ? 1 : 0, 0);
            return p;
        }

        /// <summary>motion_tiles and interpolate; motion_tiles ignores the phase.</summary>
        public static float[] Interpolate(FrameInfo f, GraphicsApi api, float phase)
        {
            var p = new float[32];
            Set(p, 0, f.RenderWidth, f.RenderHeight, f.MotionToUvX, f.MotionToUvY * TextureY(api));
            Set(p, 1, f.DisplayWidth, f.DisplayHeight, phase, f.ReverseZ ? 1 : 0);
            return p;
        }

        /// <summary>out = a × b, column-major.</summary>
        public static float[] Multiply(float[] a, float[] b)
        {
            var o = new float[16];
            for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++)
                { float s = 0; for (int k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s; }
            return o;
        }

        /// <summary>Inverse of a column-major 4×4 matrix, or null.</summary>
        public static float[] Inverse(float[] m)
        {
            var a = new double[4, 8];
            for (int r = 0; r < 4; r++) for (int c = 0; c < 8; c++) a[r, c] = c < 4 ? m[c * 4 + r] : c - 4 == r ? 1 : 0;
            for (int c = 0; c < 4; c++)
            {
                int best = c;
                for (int r = c + 1; r < 4; r++) if (Math.Abs(a[r, c]) > Math.Abs(a[best, c])) best = r;
                if (!(Math.Abs(a[best, c]) > 1e-30)) return null;
                for (int k = 0; k < 8; k++) { double t = a[c, k]; a[c, k] = a[best, k]; a[best, k] = t; }
                double inv = 1.0 / a[c, c];
                for (int k = 0; k < 8; k++) a[c, k] *= inv;
                for (int r = 0; r < 4; r++)
                {
                    double f = a[r, c];
                    if (r == c || f == 0) continue;
                    for (int k = 0; k < 8; k++) a[r, k] -= f * a[c, k];
                }
            }
            var o = new float[16];
            for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[c * 4 + r] = (float)a[r, c + 4];
            return o;
        }

        /// <summary>Takes (u, v, depth, 1) of this frame to homogeneous (u, v) of the previous one. Column-major matrices without
        /// jitter; flipY when Vulkan renders with a negative viewport height. Null when there is no inverse.</summary>
        public static float[] Reprojection(GraphicsApi api, float[] viewProj, float[] prevViewProj, bool flipY = false)
        {
            float ys = Gfx.OriginBottomLeft(api) || (Gfx.NdcYDown(api) && !flipY) ? 1f : -1f;
            bool gl = Gfx.DepthMinusOne(api);
            float[] inv = Inverse(viewProj);
            if (inv == null) return null;
            var toNdc = new float[] { 2, 0, 0, 0, 0, 2 * ys, 0, 0, 0, 0, gl ? 2 : 1, 0, -1, -ys, gl ? -1 : 0, 1 };
            var toUv = new float[] { 0.5f, 0, 0, 0, 0, 0.5f * ys, 0, 0, 0, 0, 1, 0, 0.5f, 0.5f, 0, 1 };
            return Multiply(toUv, Multiply(prevViewProj, Multiply(inv, toNdc)));
        }
    }
}
