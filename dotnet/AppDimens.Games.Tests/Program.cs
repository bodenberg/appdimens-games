// Parity + behaviour tests for AppDimens.Games (.NET). Exit code = failures.
using System;
using System.IO;
using System.Text.Json;
using System.Threading;
using AppDimens;
using AppDimens.Games;

static class Program
{
    static int fails, checks;
    static void Near(double got, double want, double tol, string what)
    {
        checks++;
        if (Math.Abs(got - want) > tol) { fails++; if (fails < 30) Console.WriteLine($"FAIL {what}: got {got:R} want {want:R}"); }
    }
    static void True(bool c, string what) { checks++; if (!c) { fails++; Console.WriteLine("FAIL " + what); } }

    /// <summary>Everything graphics.h computes, compared with the C library's own output.</summary>
    static void FollowsTheWindow()
    {
        var state = new WindowReading(1920, 1080);
        var w = new FollowedWindow(() => state);
        True(w.Metrics.Sdp(300) == 300 && w.Generation == 0, "the reference before the first frame");
        True(w.Follow() && !w.Follow(), "true once per change");
        Near(108f.Sdp(), 108, 1e-3, "the tokens follow the window");
        state = new WindowReading(600, 1000, 2f, 200f);
        True(w.Follow(), "resize");
        Near(108f.Sdp(), 60, 1e-3, "108 px at 1080p in a window of 600");
        Near(w.Metrics.Input.Dpi, 200, 1e-3, "dpi of the monitor");
        state.WidthPx = 0;
        True(!w.Follow(), "minimized");
        Near(108f.Sdp(), 60, 1e-3, "minimized keeps the sizes");
        state.WidthPx = 600;
        w.Mode = ScaleMode.Content;
        True(w.Follow(), "a setting of the game");
        Near(w.Metrics.Input.Density, 2, 1e-6, "scale of the system");
        state.ContentScale = 1;
        True(w.Follow() && w.Metrics.Input.Density == 1, "another monitor");
        w.Mode = ScaleMode.Dpi;
        w.FontScale = 1.5f;
        True(w.Follow(), "dpi mode");
        Near(w.Metrics.Input.Density, 1.25, 1e-6, "density of 200 dpi");
        Near(w.Metrics.Ssp(100) / w.Metrics.Sdp(100), 1.5, 1e-5, "text size");
        var second = new FollowedWindow(() => new WindowReading(3840, 2160), publish: false);
        float before = 108f.Sdp();
        True(second.Follow() && 108f.Sdp() == before, "a second window does not touch the tokens");
    }

    static void GraphicsGolden()
    {
        var g = JsonDocument.Parse(File.ReadAllText(Path.Combine(AppContext.BaseDirectory, "graphics-golden.json"))).RootElement;
        void Same(double got, double want, string what) => Near(got, want, 1e-5 * Math.Max(1, Math.Abs(want)), what);
        double[][] Rows(string name) => JsonSerializer.Deserialize<double[][]>(g.GetProperty(name).GetRawText());
        foreach (var v in g.GetProperty("vendors").EnumerateArray()) Same((int)GraphicsPicker.VendorFromName(v[0].GetString()), v[1].GetInt32(), "vendor " + v[0]);
        True(GraphicsPicker.VendorFromId(0x5143) == GpuVendor.Qualcomm, "vendor id");
        foreach (var r in Rows("ratio"))
        {
            var u = (Upscaler)(int)r[0]; var q = (UpscaleQuality)(int)r[1];
            Same(Upscaling.Ratio(u, q), r[2], $"ratio {u} {q}");
            Same(Upscaling.MipBias(u, Upscaling.ForPreset(u, q, 1920, 1080).Width, 1920), r[3], $"bias {u} {q}");
        }
        foreach (var r in Rows("pick"))
        {
            var d = new GraphicsDevice { Vendor = (GpuVendor)(int)r[0], Api = (GraphicsApi)(int)r[1], Upscalers = (uint)r[2], FrameGenerators = (uint)r[3], MotionVectors = r[4] != 0, LowPower = r[5] != 0 };
            True((int)GraphicsPicker.PickUpscaler(d) == (int)r[6] && (int)GraphicsPicker.PickFrameGenerator(d) == (int)r[7], "pick " + string.Join(",", r));
        }
        foreach (var r in Rows("plan"))
        {
            var p = FramePlan.Create((float)r[0], (float)r[1], (int)r[2], (float)r[3], r[4] != 0);
            string what = "plan " + string.Join(",", r);
            True(p.Multiplier == (int)r[5], what); Same(p.RenderFps, r[6], what); Same(p.DisplayFps, r[7], what); Same(p.PresentIntervalMs, r[8], what); Same(p.AddedLatencyMs, r[9], what);
        }
        foreach (var r in Rows("jitter"))
        {
            var j = Upscaling.JitterFor((uint)r[0], (int)r[1], (int)r[2], (int)r[3]);
            Same(j.Px, r[6], "px"); Same(j.Py, r[7], "py"); Same(j.ClipX, r[8], "clip x"); Same(j.ClipY, r[9], "clip y");
            float z = r[5] != 0 ? -1 : 1;
            var m = new float[] { 1, 0, 0, 0, 0, 1.75f, 0, 0, 0, 0, z, z, 0, 0, -0.25f, 0 };
            Upscaling.ApplyJitter((GraphicsApi)(int)r[4], m, j);
            for (int k = 0; k < 16; k++) Near(m[k], r[10 + k], 1e-7, "jittered projection " + k);
        }
        foreach (var r in Rows("supersample"))
        {
            var s = Upscaling.Supersample((int)r[0], (int)r[1], (float)r[2], (int)r[3]);
            True(s.Width == (int)r[4] && s.Height == (int)r[5], "supersample " + r[2]);
        }
        var gov = new FrameGovernor(120, 60, 30, 0.5f, 1f);
        float scale = 1;
        foreach (var r in Rows("governor"))
        {
            if (r[2] >= 0) gov.UpdateThermal((float)r[2]);
            for (int k = 0; k < (int)r[0]; k++) scale = gov.Update((float)r[1] * scale * scale);
            Same(scale, r[3], "governor scale"); Same(gov.Fps, r[4], "governor fps");
        }
        foreach (var r in Rows("params"))
        {
            var api = (GraphicsApi)(int)r[0]; int i = (int)r[4];
            var cur = new float[] { 1, 0, 0, 0, 0, 1.75f, 0, 0, 0, 0, -1.002f, -1, 0, 0, -0.2f, 0 };
            var prev = (float[])cur.Clone(); prev[12] = 0.05f; prev[8] = 0.01f;
            var f = new FrameInfo { RenderWidth = 854, RenderHeight = 480, DisplayWidth = (int)r[5], DisplayHeight = (int)r[6], MotionToUvX = 0.5f, MotionToUvY = -0.5f, VerticalFovRad = 1.0471976f, ReverseZ = i >= 8, Reset = i == 3 };
            f.Jitter = Upscaling.JitterFor((uint)i, 854, 480, f.DisplayWidth);
            var t = ShaderParameters.Temporal(f, api, r[1] != 0 ? ShaderParameters.Reprojection(api, cur, prev, i >= 8) : null, r[2] != 0);
            for (int k = 0; k < 32; k++) Same(t[k], r[7 + k], $"temporal {i} {k}");
            var n = ShaderParameters.Interpolate(f, api, (float)r[3]);
            for (int k = 0; k < 8; k++) Same(n[k], r[39 + k], $"interpolate {i} {k}");
        }
        True(ShaderParameters.Inverse(new float[16]) == null, "singular");
        True(FramePlan.ShouldSkip(true, false, 16, 16) && !FramePlan.ShouldSkip(false, false, 20, 16), "skip");
        True(FramePlan.Create(60, 120, 2).PresentTimeNs(0, 2) / 1000 == 16666, "present time");
    }

    static int Main()
    {
        var doc = JsonDocument.Parse(File.ReadAllText(Path.Combine(AppContext.BaseDirectory, "golden.json")));
        var strategies = doc.RootElement.GetProperty("strategies");
        foreach (var c in doc.RootElement.GetProperty("cases").EnumerateArray())
        {
            var inp = new DimenInput(c.GetProperty("w").GetDouble(), c.GetProperty("h").GetDouble(), c.GetProperty("density").GetDouble(), c.GetProperty("fontScale").GetDouble());
            inp.MultiWindow = c.GetProperty("multiWindow").GetBoolean();
            var m = new DimenMetrics(inp);
            int s = 0;
            foreach (var name in strategies.EnumerateArray())
            {
                int slot = 0;
                foreach (var f in c.GetProperty("factors").GetProperty(name.GetString()).EnumerateArray())
                {
                    double want = f.GetDouble();
                    Near(m.Factor((Strategy)s, slot), want, 3e-6 * Math.Max(1, Math.Abs(want)), $"{name}[{slot}] {inp.Width}x{inp.Height}");
                    slot++;
                }
                s++;
            }
            Near(m.ComputeFactor(Strategy.Scaled, Qualifier.SmallWidth, Inverter.Default, false, true, 0.01), c.GetProperty("customK001").GetProperty("scaled").GetDouble(), 2e-6, "k scaled");
        }
        GraphicsGolden();
        // tokens
        Token t;
        True(Token.TryParse("sdpPxiaPh", out t) && t.Px && t.Slot == 15 && t.Strategy == Strategy.Scaled, "token sdpPxiaPh");
        True(Token.TryParse("pwdp", out t) && t.Strategy == Strategy.Percent && t.Slot == 8, "token pwdp");
        True(Token.TryParse("logssp", out t) && t.Strategy == Strategy.Logarithmic && t.Kind == Kind.Sp, "token logssp");
        True(!Token.TryParse("hdpPh", out t) && !Token.TryParse("sdpaa", out t), "bad tokens");
        // games
        var surf = new Surface(3840, 2160);
        var gm = surf.ToMetrics();
        Near(gm.Sdp(64), 128, 1e-3, "4K reference sdp");
        Near(gm.Asdp(64), 64 * (1.6 + 0.4 * Math.Log(1.4)), 1e-3, "4K reference asdp");
        var v = Viewport.Compute(ViewportMode.Integer, 1366, 768, 320, 180);
        True(v.ScaleX == 4 && v.X == 43 && v.Y == 24, "integer viewport");
        var cropped = Viewport.Compute(ViewportMode.Integer, 1080, 1920, 1920, 1080);
        float ix, iy; cropped.DesignToScreen(960, 540, out ix, out iy);
        True(ix == 540 && iy == 960, "integer viewport smaller than the design keeps the centre");
        v = Viewport.Compute(ViewportMode.Fill, 2560, 1080, 1920, 1080);
        float dx, dy, sx, sy; v.ScreenToDesign(10, 20, out dx, out dy); v.DesignToScreen(dx, dy, out sx, out sy);
        Near(sx, 10, 1e-3, "fill roundtrip"); Near(sy, 20, 1e-3, "fill roundtrip y");
        var r = Upscaling.ForPreset(Upscaler.Dlss, UpscaleQuality.Balanced, 3840, 2160);
        True(r.Width == 2227 && r.Height == 1253, "dlss balanced");
        Near(Upscaling.MipBias(Upscaler.Fsr3, 1280, 1920), Math.Log(1280.0 / 1920, 2) - 1, 1e-5, "mip bias");
        True(Upscaling.JitterPhaseCount(960, 1920) == 32, "phases");
        var j = Upscaling.JitterFor(0, 960, 540, 1920);
        Near(j.Py, 1.0 / 3 - 0.5, 1e-6, "jitter");
        var vf = Fov.ForAspect(FovPolicy.Hybrid, 60 * Fov.Deg2Rad, 16f / 9, 4f / 3);
        Near(Fov.HorizontalFromVertical(vf, 4f / 3), Fov.HorizontalFromVertical(60 * Fov.Deg2Rad, 16f / 9), 1e-5, "hybrid fov");
        var p = Gfx.Ortho(GraphicsApi.Vulkan, 0, 0, 1920, 1080, 0, 1);
        Near(p[5] * 0 + p[13], -1, 1e-6, "vk ortho top=-1");
        var pp = Gfx.Perspective(GraphicsApi.D3D12, 1f, 1.5f, 0.1f, 100f, true);
        Near((pp[10] * -0.1f + pp[14]) / 0.1f, 1, 1e-4, "reverse z near=1");
        var dr = new DynamicResolution(16.6f);
        for (int i = 0; i < 400; i++) dr.Update(25f * dr.Scale * dr.Scale);
        Near(dr.Scale, Math.Sqrt(16.6 * 0.92 / 25), 0.03, "dynres");
        var band = Hud.Band(new AppDimens.Games.Rect(0, 0, 5120, 1440), 16f / 9);
        Near(band.W, 2560, 1e-3, "hud band");
        // live: concurrent publish/read
        int changed = 0;
        Live.Changed += _ => Interlocked.Increment(ref changed);
        True(GameDimens.Publish(new Surface(1920, 1080)), "publish");
        True(!GameDimens.Publish(new Surface(1920, 1080)), "identical publish ignored");
        Near(GameDimens.Px(64), 64, 1e-4, "1080p identity");
        bool stop = false; long bad = 0, reads = 0;
        var readers = new Thread[3];
        for (int i = 0; i < 3; i++)
        {
            readers[i] = new Thread(() =>
            {
                while (!Volatile.Read(ref stop))
                {
                    var m = Live.Current;
                    if (Math.Abs(m.Factor(Strategy.Scaled, 0) - m.Sw / 300.0) > 1e-5 * m.Sw / 300.0) Interlocked.Increment(ref bad);
                    Interlocked.Increment(ref reads);
                }
            });
            readers[i].Start();
        }
        for (int i = 0; i < 20000; i++) GameDimens.Publish(new Surface(800 + i % 3000, 600 + i % 1700));
        Volatile.Write(ref stop, true);
        foreach (var th in readers) th.Join();
        True(bad == 0, "torn reads");
        Console.WriteLine($"stress: {reads} reads, {bad} inconsistent, {changed} change events");
        // Family token API (the AppDimens.Net way): 64f.Sdp(), 64.ASdp(), 18f.Ssp() — from Live.Current
        GameDimens.Publish(new Surface(3840, 2160));
        var lm = Live.Current;
        Near(64f.Sdp(), lm.Sdp(64f), 1e-5, "64f.Sdp()");
        Near(64.ASdp(), lm.Asdp(64f), 1e-5, "64.ASdp()");
        Near(18f.Ssp(), lm.Ssp(18f), 1e-5, "18f.Ssp()");
        Near(10f.HdpLw(), lm.Resolve("hdpLw", 10f), 1e-5, "10f.HdpLw()");
        Near(10f.LOGSsp(), lm.Resolve("logssp", 10f), 1e-5, "10f.LOGSsp()");
        Near(10f.FTWemia(), lm.Resolve("ftwemia", 10f), 1e-5, "10f.FTWemia()");
        Near(10f.SdpPx(), lm.Resolve("sdpPx", 10f), 1e-5, "10f.SdpPx()");
        Near(10f.DGSdpa(), lm.Resolve("dgsdpa", 10f), 1e-5, "10f.DGSdpa()");
        FollowsTheWindow();
        Console.WriteLine($"csharp: {checks} checks, {fails} failures");
        return fails;
    }
}
