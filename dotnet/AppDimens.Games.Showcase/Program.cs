// AppDimens Games example for .NET: every strategy, custom strategies (code, formula, JSON), resize, physical units, text,
// the window and its viewports, and a 3D scene with upscaling.
//   dotnet run                    opens a window; resize it, change the scale mode and the text size
//   dotnet run -- --check [dir]   draws every page at several window sizes, checks them and saves the pictures. For CI
using System.Numerics;
using AppDimens;
using AppDimens.Games;
using AppDimensGames.Custom;
using Raylib_cs;
using Showcase;
using static Raylib_cs.Raylib;
using Orientation = AppDimens.Orientation;
using Rectangle = Raylib_cs.Rectangle;
using TvClass = AppDimens.Games.DeviceClass;

var checking = args.Length > 0 && args[0] == "--check";
SetTraceLogLevel(TraceLogLevel.Warning);
SetConfigFlags(checking ? ConfigFlags.HiddenWindow : ConfigFlags.ResizableWindow | ConfigFlags.HighDpiWindow | ConfigFlags.VSyncHint);
InitWindow(1280, 720, "AppDimens Games for .NET");
if (!IsWindowReady()) return 1;
try
{
    using var app = new App(checking ? 60 : GetMonitorRefreshRate(GetCurrentMonitor()));
    if (checking) return app.Check(args.Length > 1 ? args[1] : null);
    app.Run();
    return 0;
}
finally { CloseWindow(); }

enum Page { Strategies, Custom, Resize, Units, Text, Window, Upscaling }

sealed class App : IDisposable
{
    static readonly Color Background = new(13, 15, 20, 255), Card = new(23, 27, 38, 255), Accent = new(0, 229, 255, 255),
        Warm = new(255, 196, 0, 255), Light = new(230, 234, 242, 255), Muted = new(154, 163, 181, 255);
    static readonly string[] Tokens = { "sdp", "asdp", "psdp", "pwsdp", "fsdp", "isdp", "logsdp", "dgsdp", "prsdp", "ftsdp", "flsdp", "dsdp" };
    const string Formula = "base * pow(sw / 360, 0.8)";

    readonly ScalingStrategy _arcade = AppDimensGames.Custom.CustomGames.CustomScaleStrategy(
        s => Math.Clamp(s.Sw / 360f, 0.85f, 1.6f) * (s.Landscape ? 0.9f : 1f), "arcadeHud");
    readonly Scene _scene;

    readonly FollowedWindow _window; // everything on the screen comes from it, and it follows the window by itself
    DimenMetrics _m => _window.Metrics;
    WindowReading? _test;              // a size that is not the one of the window, for --check
    ScreenSnapshot _screen = new(300, 533);
    Page _page;
    ScaleMode _mode = ScaleMode.Reference;
    Mode _upscaling = Mode.Fsr1;
    UpscaleQuality _quality = UpscaleQuality.Quality;
    bool _governor = true, _clicked;
    float _width => _window.State.WidthPx;
    float _height => _window.State.HeightPx;
    float _fontScale = 1, _margin, _x, _y, _clock;
    Texture2D _image;

    public App(float refreshHz)
    {
        _scene = new Scene(refreshHz);
        _window = new FollowedWindow(() => _test ?? ReadWindow()); // the sizes below are for 1080p, the default reference
        ScalingStrategies.LoadJson(File.ReadAllText(Path.Combine(AppContext.BaseDirectory, "strategies.json")));
    }

    public void Dispose() => _scene.Dispose();

    static WindowReading ReadWindow()
    {
        int monitor = GetCurrentMonitor(), mm = GetMonitorPhysicalWidth(monitor);
        return new WindowReading(GetRenderWidth(), GetRenderHeight(), GetWindowScaleDPI().X, mm > 0 ? GetMonitorWidth(monitor) * 25.4f / mm : 0);
    }

    void Follow()
    {
        (_window.Mode, _window.FontScale) = (_mode, _fontScale);
        if (!_window.Follow()) return;
        var i = _m.Input;
        _screen = new ScreenSnapshot((float)i.Width, (float)i.Height, (float)_m.Sw, (float)i.Density, _fontScale, _m.IsLandscape);
    }

    public void Run()
    {
        while (!WindowShouldClose())
        {
            Follow();
            var scale = _window.State.ContentScale;
            RenderScene(GetFrameTime());
            BeginDrawing();
            // Everything is laid out in physical pixels: undo the scale that raylib applies on high-density screens.
            Rlgl.PushMatrix();
            Rlgl.Scalef(1 / scale, 1 / scale, 1);
            SetMouseScale(scale, scale);
            Draw(GetFrameTime());
            Rlgl.PopMatrix();
            EndDrawing();
        }
    }

    void RenderScene(float seconds) { if (_page == Page.Upscaling) _image = _scene.Render(_upscaling, _quality, _governor, (int)_width, (int)_height, seconds); }

    void Draw(float seconds)
    {
        _clicked = IsMouseButtonPressed(MouseButton.Left);
        ClearBackground(Background);
        if (_page == Page.Upscaling) DrawTextureRec(_image, new Rectangle(0, 0, _image.Width, -_image.Height), Vector2.Zero, Color.White);
        _margin = Px(16);
        (_x, _y) = (_margin, _margin);
        foreach (var page in Enum.GetValues<Page>()) if (Button(page.ToString(), page == _page)) _page = page;
        NextRow();
        switch (_page)
        {
            case Page.Strategies: Strategies(); break;
            case Page.Custom: Custom(); break;
            case Page.Resize: Resize(seconds); break;
            case Page.Units: Units(); break;
            case Page.Text: Texts(); break;
            case Page.Window: Window(); break;
            case Page.Upscaling: UpscalingPage(); break;
        }
        // The settings that change every number above.
        (_x, _y) = (_margin, _height - _margin - Px(44));
        foreach (var (name, mode) in new[] { ("reference 1080p", ScaleMode.Reference), ("content scale", ScaleMode.Content), ("physical dpi", ScaleMode.Dpi) })
            if (Button(name, _mode == mode)) _mode = mode;
        if (Button("text -", false)) _fontScale = Math.Max(0.8f, _fontScale - 0.1f);
        if (Button("text +", false)) _fontScale = Math.Min(2, _fontScale + 0.1f);
    }

    // In reference mode the result already is in pixels; in the other two it is in dp and needs the density.
    float Density => _mode == ScaleMode.Reference ? 1 : (float)_m.Input.Density;
    float Px(float v, Strategy s = Strategy.Auto) => _mode == ScaleMode.Reference ? _m.Dp(s, 0, v) : _m.Px(s, 0, v / 2);
    float TextPx(float v) => Px(v) * _fontScale;

    static Vector2 Size(string text, float size) => MeasureTextEx(GetFontDefault(), text, size, size / 10);
    static void Text(string text, float x, float y, float size, Color c) => DrawTextEx(GetFontDefault(), text, new Vector2(x, y), size, size / 10, c);

    void Line(string text, Color? color = null, float size = 20)
    {
        var s = TextPx(size);
        Text(text, _margin, _y, s, color ?? Light);
        _y += s * 1.3f * (1 + text.Count(c => c == '\n'));
    }

    bool Button(string label, bool selected)
    {
        float s = TextPx(20), pad = Px(12), h = Math.Max(s + 2 * pad, Px(44)), w = Size(label, s).X + 2 * pad;
        if (_x + w > _width - _margin && _x > _margin) { _x = _margin; _y += h + Px(6); }
        var r = new Rectangle(_x, _y, w, h);
        DrawRectangleRec(r, selected ? Accent : Card);
        Text(label, _x + pad, _y + (h - s) / 2, s, selected ? Color.Black : Light);
        _x += w + Px(6);
        return _clicked && CheckCollisionPointRec(GetMousePosition(), r);
    }

    void NextRow() { _x = _margin; _y += Px(44) + TextPx(20); }

    void Bar(string name, string code, float sizePx)
    {
        var s = TextPx(18);
        Text(name, _margin, _y, s, Light);
        Text($"{code} = {sizePx:0.0} px", _margin + (_width - 2 * _margin) * 0.45f, _y, s, Muted);
        _y += s * 1.1f;
        DrawRectangleRec(new Rectangle(_margin, _y, sizePx, Px(8)), Accent);
        _y += Px(14);
    }

    void Strategies()
    {
        Line("The same 100 units in every strategy", Warm, 26);
        foreach (var s in Enum.GetValues<Strategy>()) Bar(s.ToString(), $"100 {Tokens[(int)s]}", Px(100, s));
        // Any token of the family also works as text, e.g. from a file: width, aspect ratio, split screen, text...
        foreach (var t in new[] { "sdpa", "sdpi", "hdp", "wdp" }) Bar(t, $"Resolve(\"{t}\", 100)", _m.Resolve(t, 100) * Density);
    }

    float CustomPx(ScalingStrategy s, float v) => s.Scale(v, _screen) * Density;

    void Custom()
    {
        Line("In code", Warm, 26);
        Bar("arcadeHud", "CustomScaleStrategy(...)", CustomPx(_arcade, 100));
        Line("In a formula", Warm, 26);
        Bar(Formula, "ScalingStrategies.Formula(...)", CustomPx(ScalingStrategies.Formula(Formula), 100));
        Line("In JSON: edit strategies.json", Warm, 26);
        foreach (var id in new[] { "brand", "brandText", "hud" }) Bar(id, $"Require(\"{id}\")", CustomPx(ScalingStrategies.Require(id), 100));
        Line(ScalingStrategies.Require("brand").Explain(_screen), Muted, 16);
        Line("Presets", Warm, 26);
        foreach (var id in new[] { "tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText" })
            Bar(id, $"Require(\"{id}\")", CustomPx(ScalingStrategies.Require(id), 100));
    }

    void Resize(float seconds)
    {
        Line("Largest size that fits", Warm, 26);
        Line("The box changes; the text and the grid take the largest step that fits.", Muted, 18);
        _clock += seconds;
        var box = new Rectangle(_margin, _y, (_width - 2 * _margin) * (0.6f + 0.35f * MathF.Sin(_clock)), Px(150));
        void Frame(Rectangle r) => DrawRectangleLinesEx(r, Math.Max(1, Px(2)), Muted);
        Frame(box);
        const string title = "GAME OVER";
        var size = new ResizeRange(8, 400, 1).Fit(v => { var t = Size(title, v); return t.X <= box.Width && t.Y <= box.Height; });
        Text(title, box.X, box.Y, size, Warm);
        _y += box.Height + Px(8);
        Line($"ResizeRange.Fit -> text of {size:0} px", Muted, 18);
        float room = box.Width / 6 - Px(6), high = Px(110);
        var side = new ResizeRange(8, 200, 2).Fit(v => v <= room && v <= high);
        for (var i = 0; i < 6; i++) Frame(new Rectangle(_margin + i * (side + Px(6)), _y, side, side));
        _y += side + Px(8);
        Line($"inventory of 6: {side:0} px each", Muted, 18);
    }

    void Units()
    {
        Line("Physical sizes", Warm, 26);
        Line($"From the {_m.Input.Dpi:0} dpi that the monitor reports. Hold a ruler to the screen.", Muted, 18);
        Bar("10 mm", "MmPx(10)", _m.MmPx(10));
        Bar("5 cm", "CmPx(5)", _m.CmPx(5));
        Bar("1 inch", "InchPx(1)", _m.InchPx(1));
        Bar("Smallest touch target (9 mm)", "Hud.MinTouchPx", Hud.MinTouchPx(_m));
        Bar("Smallest text for a TV", "Hud.MinTextPx(Tv)", Hud.MinTextPx(TvClass.Tv, _height, _m));
    }

    void Texts()
    {
        Line($"Text, at a font scale of {_fontScale:0.0} (buttons below)", Warm, 26);
        void Sample(string text, float size) { Text(text, _margin, _y, size, Light); _y += size * 1.4f; }
        var d = _mode == ScaleMode.Reference ? 1 : (float)_m.Input.Density / 2;
        Sample("30 ssp follows the screen and the setting", _m.Ssp(30) * d);
        Sample("30 sem ignores the setting", _m.Sem(30) * d);
        Sample("30 assp grows more slowly on big screens", _m.Assp(30) * d);
        Sample("readableText stops at 1.3x", ScalingStrategies.Require("readableText").Resolve(_screen).ScaleSpDp(30) * d);
        Sample("gameHud ignores the setting", ScalingStrategies.Require("gameHud").Resolve(_screen).ScaleSpDp(30) * d);
    }

    void Window()
    {
        Line("This window", Warm, 26);
        Line($"{_width} x {_height} px, {(_m.IsLandscape ? Orientation.Landscape : Orientation.Portrait)}\n{_m.Input.Width:0.0} x {_m.Input.Height:0.0} units, density {_m.Input.Density:0.000}, smallest width {_m.Sw:0.0}");
        Bar("60, or 120 in landscape", "IsLandscape ? 120 : 60", Px(_m.IsLandscape ? 120 : 60));
        Line("A 1920 x 1080 world in this window: the window is blue, the world yellow", Warm, 22);
        var modes = Enum.GetValues<ViewportMode>();
        float cell = Math.Min((_width - 2 * _margin) / modes.Length, Px(220)), k = cell * 0.55f / Math.Max(_width, _height);
        for (var i = 0; i < modes.Length; i++)
        {
            var v = Viewport.Compute(modes[i], _width, _height, 1920, 1080);
            v.DesignToScreen(0, 0, out var ax, out var ay);
            v.DesignToScreen(1920, 1080, out var bx, out var by);
            float ox = _margin + i * cell + (cell - _width * k) / 2, oy = _y + (cell - _height * k) / 2;
            DrawRectangleV(new Vector2(ox, oy), new Vector2(_width * k, _height * k), Fade(Accent, 0.35f));
            DrawRectangleLinesEx(new Rectangle(ox + ax * k, oy + ay * k, (bx - ax) * k, (by - ay) * k), 2, Warm);
            Text(modes[i].ToString(), _margin + i * cell, _y + cell, TextPx(16), Muted);
        }
        _y += cell + TextPx(30);
        var safe = Hud.SafeRect(_width, _height, default, 0.05f);
        Line($"safe area for a TV: {safe.X:0}, {safe.Y:0}, {safe.W:0} x {safe.H:0}; HUD band of 16:9: {Hud.Band(safe, 16f / 9).W:0} wide", Muted, 18);
        var fov = Fov.ForAspect(FovPolicy.HorPlus, 60 * Fov.Deg2Rad, 16f / 9, _width / _height);
        Line($"60 degrees of vertical FOV at 16:9 show {Fov.HorizontalFromVertical(fov, _width / _height) * Fov.Rad2Deg:0} horizontal degrees here", Muted, 18);
    }

    void UpscalingPage()
    {
        foreach (var (name, mode) in new[] { ("native", Mode.Native), ("FSR 1", Mode.Fsr1), ("SGSR 1", Mode.Sgsr1), ("supersampling", Mode.Supersample) })
            if (Button(name, _upscaling == mode)) _upscaling = mode;
        NextRow();
        foreach (var q in new[] { UpscaleQuality.Quality, UpscaleQuality.Balanced, UpscaleQuality.Performance })
            if (Button(q.ToString(), _quality == q)) _quality = q;
        if (Button("governor", _governor)) _governor = !_governor;
        NextRow();
        // The HUD is drawn over the finished image, so it is sharp at any render scale.
        var s = TextPx(18);
        var size = Size(_scene.Status, s);
        DrawRectangleRec(new Rectangle(_margin, _y, size.X + Px(20), size.Y + Px(20)), Fade(Background, 0.75f));
        Text(_scene.Status, _margin + Px(10), _y + Px(10), s, Light);
    }

    public int Check(string? folder)
    {
        var failures = 0;
        void Measure(float w, float h) { _test = new WindowReading(w, h, 1, 96); Follow(); }
        void Expect(bool ok, string what) { if (!ok) { failures++; Console.WriteLine($"FAIL {what}"); } }
        if (folder != null) Directory.CreateDirectory(folder);
        void Shot(string name)
        {
            var canvas = LoadRenderTexture((int)_width, (int)_height);
            RenderScene(1f / 60);
            BeginTextureMode(canvas);
            Draw(1f / 60);
            EndTextureMode();
            var image = LoadImageFromTexture(canvas.Texture);
            ImageFlipVertical(ref image);
            var colors = new HashSet<int>();
            for (var i = 0; i < image.Width * image.Height; i += 37) colors.Add(ColorToInt(GetImageColor(image, i % image.Width, i / image.Width)));
            Expect(colors.Count >= 4, $"{name}: almost nothing was drawn");
            if (folder != null) Expect(ExportImage(image, Path.Combine(folder, name + ".png")), $"{name}: not saved");
            UnloadImage(image);
            UnloadRenderTexture(canvas);
        }
        foreach (var (w, h, name) in new[] { (1920, 1080, "wide"), (1080, 1920, "tall"), (2560, 1080, "ultrawide"), (3840, 2160, "4k") })
        {
            Measure(w, h);
            foreach (var page in Enum.GetValues<Page>().Where(p => p != Page.Upscaling)) { _page = page; Shot($"{name}-{page}"); }
            if (w > 1920) continue;
            _page = Page.Upscaling;
            (_quality, _governor) = (UpscaleQuality.Performance, false);
            foreach (var mode in Enum.GetValues<Mode>())
            {
                _upscaling = mode;
                Shot($"{name}-upscaling-{mode}");
                var expected = mode switch { Mode.Native => 1f, Mode.Supersample => 1.5f, _ => 0.5f };
                Expect(MathF.Abs(_scene.RenderSize.X / w - expected) < 0.01f, $"{mode}: renders {_scene.RenderSize.X} for {w}");
            }
        }
        // The governor lowers the resolution when the GPU is late (a software renderer always is).
        (_page, _governor, _upscaling) = (Page.Upscaling, true, Mode.Native);
        Measure(1920, 1080);
        for (var i = 0; i < 30; i++) { RenderScene(1f / 60); BeginDrawing(); EndDrawing(); }
        Shot("governor");
        Expect(_scene.GpuMilliseconds > 0, "the GPU timer works");
        Expect(_scene.GpuMilliseconds < 20 || _scene.RenderSize.X < 1920, $"the governor lowers the resolution at {_scene.GpuMilliseconds:0} ms");
        // At the reference resolution every strategy returns the design value.
        Measure(1080, 1920);
        Expect(MathF.Abs(_m.Sdp(100) - 100) < 0.01f, "100 sdp at 1080p is 100 px");
        // The real window: what is drawn follows its size without being told.
        _test = null;
        foreach (var (w, h) in new[] { (800, 600), (600, 1000) })
        {
            SetWindowSize(w, h);
            for (var i = 0; i < 100 && GetRenderWidth() != w; i++) { WaitTime(0.02); PollInputEvents(); } // the system takes a moment
            Follow();
            Expect(_width == GetRenderWidth() && _height == GetRenderHeight(), "follows the window");
            Expect(MathF.Abs(_m.Sdp(108) - 60) < 0.01f, "108 sdp is 60 px in a window of 600");
        }
        Console.WriteLine($"showcase: {failures} failures");
        return failures == 0 ? 0 : 1;
    }
}
