// AppDimens Games example for Unity: every strategy, custom strategies (code, formula, JSON), resize, physical units, text,
// the window and its viewports, and a 3D scene with render scale and the governor. Press Play in any scene, even an empty one.
using System;
using System.Collections.Generic;
using AppDimens;
using AppDimens.Games;
using AppDimens.Games.Unity;
using AppDimensGames.Custom;
using UnityEngine;
using DeviceClass = AppDimens.Games.DeviceClass;
using Rect = UnityEngine.Rect;
using ScaleMode = AppDimens.Games.ScaleMode;

public sealed class Showcase : MonoBehaviour
{
    enum Page { Strategies, Custom, Resize, Units, Text, Window, Upscaling }

    static readonly Color Background = new Color(0.05f, 0.06f, 0.08f), Card = new Color(0.09f, 0.11f, 0.15f), Accent = new Color(0f, 0.9f, 1f),
        Warm = new Color(1f, 0.77f, 0f), Muted = new Color(0.6f, 0.64f, 0.71f);
    static readonly string[] Tokens = { "sdp", "asdp", "psdp", "pwsdp", "fsdp", "isdp", "logsdp", "dgsdp", "prsdp", "ftsdp", "flsdp", "dsdp" };
    const string Formula = "base * pow(sw / 360, 0.8)";

    Page _page;
    UpscaleQuality _quality = UpscaleQuality.Quality;
    bool _governed = true;
    float _x, _y, _margin, _clock;
    GUIStyle _style;
    ScalingStrategy _arcade;
    ScreenSnapshot _screen;
    ShowcaseWorld _world;

    [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
    static void Begin() { new GameObject("AppDimens Showcase").AddComponent<Showcase>(); }

    void Awake()
    {
        _arcade = CustomGames.CustomScaleStrategy(s => Mathf.Clamp(s.Sw / 360f, 0.85f, 1.6f) * (s.Landscape ? 0.9f : 1f), "arcadeHud");
        ScalingStrategies.LoadJson(Resources.Load<TextAsset>("strategies").text);
        _world = gameObject.AddComponent<ShowcaseWorld>();
    }

    // The only subscription that is needed: it fires when the window, the rotation, the monitor or a setting changes.
    void OnEnable() { AppDimensScreen.Changed += Measure; Measure(Live.Current); }
    void OnDisable() { AppDimensScreen.Changed -= Measure; }

    void Measure(DimenMetrics m)
    {
        _screen = new ScreenSnapshot((float)m.Input.Width, (float)m.Input.Height, (float)m.Sw, (float)m.Input.Density, (float)m.Input.FontScale, m.IsLandscape);
    }

    void Update() { _clock += Time.deltaTime; _world.Show(_page == Page.Upscaling, _quality, _governed); }

    // Sizes of this app are px at 1080p; in the other two modes they are halved into dp, which need the density.
    static bool Reference { get { return AppDimensScreen.Instance.mode == ScaleMode.Reference; } }
    static float Density { get { return Reference ? 1f : (float)Live.Current.Input.Density; } }
    static float Px(float v, Strategy s = Strategy.Auto) { return Reference ? Live.Current.Dp(s, 0, v) : Live.Current.Px(s, 0, v / 2f); }
    static float TextPx(float v) { return Px(v) * (float)Live.Current.Input.FontScale; }

    void OnGUI()
    {
        if (_style == null) _style = new GUIStyle(GUI.skin.label) { wordWrap = false, richText = false, clipping = TextClipping.Overflow };
        if (_page == Page.Upscaling) GUI.DrawTexture(new Rect(0, 0, Screen.width, Screen.height), _world.Image);
        else Fill(new Rect(0, 0, Screen.width, Screen.height), Background);

        // The notch of a phone, and the overscan of a TV, are already out of this rectangle.
        var safe = AppDimensScreen.SafeArea;
        _margin = Px(16);
        _x = safe.X + _margin; _y = safe.Y + _margin;
        foreach (Page page in Enum.GetValues(typeof(Page))) if (Button(page.ToString(), page == _page)) _page = page;
        NextRow();
        switch (_page)
        {
            case Page.Strategies: Strategies(); break;
            case Page.Custom: Custom(); break;
            case Page.Resize: Resize(); break;
            case Page.Units: Units(); break;
            case Page.Text: Texts(); break;
            case Page.Window: Window(); break;
            case Page.Upscaling: UpscalingPage(); break;
        }
        // The settings that change every number above.
        _x = safe.X + _margin; _y = safe.Y + safe.H - _margin - Px(44);
        var screen = AppDimensScreen.Instance;
        foreach (ScaleMode mode in Enum.GetValues(typeof(ScaleMode)))
            if (Button(mode.ToString(), screen.mode == mode)) { screen.mode = mode; screen.Refresh(); }
        if (Button("text -", false)) { screen.textScale = Mathf.Max(0.8f, screen.textScale - 0.1f); screen.Refresh(); }
        if (Button("text +", false)) { screen.textScale = Mathf.Min(2f, screen.textScale + 0.1f); screen.Refresh(); }
    }

    static void Fill(Rect r, Color c) { GUI.color = c; GUI.DrawTexture(r, Texture2D.whiteTexture); GUI.color = Color.white; }

    static void Outline(Rect r, Color c)
    {
        float t = Mathf.Max(1f, Px(2));
        Fill(new Rect(r.x, r.y, r.width, t), c); Fill(new Rect(r.x, r.y + r.height - t, r.width, t), c);
        Fill(new Rect(r.x, r.y, t, r.height), c); Fill(new Rect(r.x + r.width - t, r.y, t, r.height), c);
    }

    Vector2 Size(string text, float size) { _style.fontSize = Mathf.Max(1, Mathf.RoundToInt(size)); return _style.CalcSize(new GUIContent(text)); }

    Vector2 Text(string text, float x, float y, float size, Color c)
    {
        Vector2 room = Size(text, size);
        _style.normal.textColor = c;
        GUI.Label(new Rect(x, y, room.x, room.y), text, _style);
        return room;
    }

    void Line(string text, Color c, float size = 20) { _y += Text(text, _margin, _y, TextPx(size), c).y; }

    bool Button(string label, bool selected)
    {
        Vector2 text = Size(label, TextPx(20));
        float pad = Px(12), w = text.x + 2 * pad, h = Mathf.Max(text.y + pad, Px(44));
        if (_x + w > Screen.width - _margin && _x > _margin) { _x = _margin; _y += h + Px(6); }
        var r = new Rect(_x, _y, w, h);
        Fill(r, selected ? Accent : Card);
        Text(label, _x + pad, _y + (h - text.y) / 2f, TextPx(20), selected ? Color.black : Color.white);
        _x += w + Px(6);
        return GUI.Button(r, GUIContent.none, GUIStyle.none);
    }

    void NextRow() { _x = _margin; _y += Px(44) + TextPx(20); }

    void Bar(string name, string code, float sizePx)
    {
        Line(name + "    " + code + " = " + sizePx.ToString("0.0") + " px", Muted, 18);
        Fill(new Rect(_margin, _y, sizePx, Px(8)), Accent);
        _y += Px(14);
    }

    void Strategies()
    {
        Line("The same 100 units in every strategy", Warm, 26);
        foreach (Strategy s in Enum.GetValues(typeof(Strategy))) Bar(s.ToString(), "100 " + Tokens[(int)s], Px(100, s));
        // Any token of the family also works as text, e.g. from a file: width, aspect ratio, split screen, text...
        foreach (string t in new[] { "sdpa", "sdpi", "hdp", "wdp" }) Bar(t, "AppDimensScreen.Resolve(\"" + t + "\", 100)", AppDimensScreen.Resolve(t, 100) * Density);
    }

    float CustomPx(ScalingStrategy s, float v) { return s.Scale(v, _screen) * Density; }

    void Custom()
    {
        Line("In code", Warm, 26);
        Bar("arcadeHud", "CustomScaleStrategy(...)", CustomPx(_arcade, 100));
        Line("In a formula", Warm, 26);
        Bar(Formula, "ScalingStrategies.Formula(...)", CustomPx(ScalingStrategies.Formula(Formula), 100));
        Line("In JSON: edit Resources/strategies.json", Warm, 26);
        foreach (string id in new[] { "brand", "brandText", "hud" }) Bar(id, "Require(\"" + id + "\")", CustomPx(ScalingStrategies.Require(id), 100));
        Line("Presets", Warm, 26);
        foreach (string id in new[] { "tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText" })
            Bar(id, "Require(\"" + id + "\")", CustomPx(ScalingStrategies.Require(id), 100));
    }

    void Resize()
    {
        Line("Largest size that fits", Warm, 26);
        Line("The box changes; the text and the grid take the largest step that fits.", Muted, 18);
        var box = new Rect(_margin, _y, (Screen.width - 2 * _margin) * (0.6f + 0.35f * Mathf.Sin(_clock)), Px(150));
        Outline(box, Muted);
        const string title = "GAME OVER";
        float size = new ResizeRange(8, 400, 1).Fit(v => { Vector2 t = Size(title, v); return t.x <= box.width && t.y <= box.height; });
        Text(title, box.x, box.y, size, Warm);
        _y += box.height + Px(8);
        Line("ResizeRange.Fit -> text of " + size + " px", Muted, 18);
        float room = box.width / 6 - Px(6), high = Px(110);
        float side = new ResizeRange(8, 200, 2).Fit(v => v <= room && v <= high);
        for (int i = 0; i < 6; i++) Outline(new Rect(_margin + i * (side + Px(6)), _y, side, side), Muted);
        _y += side + Px(8);
        Line("inventory of 6: " + side + " px each", Muted, 18);
    }

    void Units()
    {
        DimenMetrics m = Live.Current;
        Line("Physical sizes", Warm, 26);
        Line("From the " + m.Input.Dpi.ToString("0") + " dpi that the screen reports. Hold a ruler to it.", Muted, 18);
        Bar("10 mm", "MmPx(10)", m.MmPx(10));
        Bar("5 cm", "CmPx(5)", m.CmPx(5));
        Bar("1 inch", "InchPx(1)", m.InchPx(1));
        Bar("Smallest touch target (9 mm)", "Hud.MinTouchPx", Hud.MinTouchPx(m));
        Bar("Smallest text for a TV", "Hud.MinTextPx(Tv)", Hud.MinTextPx(DeviceClass.Tv, Screen.height, m));
    }

    void Texts()
    {
        DimenMetrics m = Live.Current;
        Line("Text, at a font scale of " + m.Input.FontScale.ToString("0.0") + " (buttons below)", Warm, 26);
        float d = Reference ? 1f : Density / 2f;
        var samples = new List<KeyValuePair<string, float>>
        {
            new KeyValuePair<string, float>("30f.Ssp() follows the screen and the setting", m.Ssp(30)),
            new KeyValuePair<string, float>("30f.Sem() ignores the setting", m.Sem(30)),
            new KeyValuePair<string, float>("30f.ASsp() grows more slowly on big screens", m.Assp(30)),
            new KeyValuePair<string, float>("readableText stops at 1.3x", ScalingStrategies.Require("readableText").Resolve(_screen).ScaleSpDp(30)),
            new KeyValuePair<string, float>("gameHud ignores the setting", ScalingStrategies.Require("gameHud").Resolve(_screen).ScaleSpDp(30)),
        };
        foreach (var s in samples) _y += Text(s.Key, _margin, _y, s.Value * d, Color.white).y;
    }

    void Window()
    {
        DimenMetrics m = Live.Current;
        float w = Screen.width, h = Screen.height;
        Line("This window", Warm, 26);
        Line(w + " x " + h + " px, " + (m.IsLandscape ? "landscape" : "portrait") + ", " + m.Input.Width.ToString("0.0") + " x " + m.Input.Height.ToString("0.0") + " units", Color.white);
        Bar("60, or 120 in landscape", "IsLandscape ? 120 : 60", Px(m.IsLandscape ? 120 : 60));
        Line("A 1920 x 1080 world in this window: the window is blue, the world yellow", Warm, 22);
        var modes = (ViewportMode[])Enum.GetValues(typeof(ViewportMode));
        float cell = Mathf.Min((w - 2 * _margin) / modes.Length, Px(220)), k = cell * 0.55f / Mathf.Max(w, h);
        for (int i = 0; i < modes.Length; i++)
        {
            Viewport v = Viewport.Compute(modes[i], w, h, 1920, 1080);
            v.DesignToScreen(0, 0, out float ax, out float ay);
            v.DesignToScreen(1920, 1080, out float bx, out float by);
            float ox = _margin + i * cell + (cell - w * k) / 2, oy = _y + (cell - h * k) / 2;
            Fill(new Rect(ox, oy, w * k, h * k), new Color(0f, 0.9f, 1f, 0.35f));
            Outline(new Rect(ox + ax * k, oy + ay * k, (bx - ax) * k, (by - ay) * k), Warm);
            Text(modes[i].ToString(), _margin + i * cell, _y + cell, TextPx(16), Muted);
        }
        _y += cell + TextPx(30);
        AppDimens.Games.Rect tv = Hud.SafeRect(w, h, default(Insets), 0.05f);
        Line("safe area of a TV: " + tv.X.ToString("0") + ", " + tv.Y.ToString("0") + "; HUD band of 16:9: " + Hud.Band(tv, 16f / 9f).W.ToString("0") + " wide", Muted, 18);
    }

    void UpscalingPage()
    {
        foreach (UpscaleQuality q in new[] { UpscaleQuality.NativeAA, UpscaleQuality.Quality, UpscaleQuality.Balanced, UpscaleQuality.Performance })
            if (Button(q.ToString(), _quality == q)) _quality = q;
        if (Button("governor", _governed)) _governed = !_governed;
        NextRow();
        // The HUD is drawn over the finished image, so it is sharp at any render scale.
        Vector2 room = Size(_world.Status, TextPx(18));
        Fill(new Rect(_margin, _y, room.x + Px(20), room.y + Px(20)), new Color(0.05f, 0.06f, 0.08f, 0.75f));
        Text(_world.Status, _margin + Px(10), _y + Px(10), TextPx(18), Color.white);
    }
}
