// AppDimens Games example: every strategy, custom strategies (code, formula, JSON), resize, physical units, text, the
// window and its viewports, and a 3D scene with upscaling and frame generation.
//   showcase                 opens a window; resize it, change the scale mode and the text size and look at the numbers
//   showcase --check [dir]   draws every page at several window sizes, checks them and saves the pictures. For CI
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include "scene.hpp" // OpenGL before raylib
#include "raylib.h"
#include "rlgl.h"
#include "appdimens/window.h" // after raylib.h: it follows the window of raylib
#include "appdimens/appdimens_custom.h"

namespace {
constexpr Color Background{13, 15, 20, 255}, Card{23, 27, 38, 255}, Accent{0, 229, 255, 255}, Warm{255, 196, 0, 255},
    Light{230, 234, 242, 255}, Muted{154, 163, 181, 255};

enum class Page { Strategies, Custom, Resize, Units, Text, Window, Upscaling, Count };
constexpr std::array PageNames{"Strategies", "Custom", "Resize", "Units", "Text", "Window", "Upscaling"};

struct Strategy { const char *name, *token; ad_strategy id; };
constexpr std::array Strategies{
    Strategy{"Scaled", "sdp", AD_SCALED}, Strategy{"Auto", "asdp", AD_AUTO}, Strategy{"Percent", "psdp", AD_PERCENT},
    Strategy{"Power", "pwsdp", AD_POWER}, Strategy{"Fluid", "fsdp", AD_FLUID}, Strategy{"Interpolated", "isdp", AD_INTERPOLATED},
    Strategy{"Logarithmic", "logsdp", AD_LOGARITHMIC}, Strategy{"Diagonal", "dgsdp", AD_DIAGONAL}, Strategy{"Perimeter", "prsdp", AD_PERIMETER},
    Strategy{"Fit", "ftsdp", AD_FIT}, Strategy{"Fill", "flsdp", AD_FILL}, Strategy{"Density", "dsdp", AD_DENSITY}};
static_assert(Strategies.size() == AD_STRATEGY_COUNT);

constexpr const char *Formula = "base * pow(sw / 360, 0.8)";

double arcade_factor(const adc_screen *s, void *) { return std::clamp(s->smallest_width / 360.0, 0.85, 1.6) * (s->landscape ? 0.9 : 1.0); }

class App {
public:
    App() {
        adg_window_init(&screen); // the sizes below are for 1080p, the default reference
        arcade = adc_custom_factor("arcadeHud", arcade_factor, nullptr);
        std::ifstream file(SHOWCASE_DIR "/strategies.json");
        std::stringstream text;
        text << file.rdbuf();
        char error[256] = "";
        json_ok = adc_load_json(text.str().c_str(), error, sizeof error) != 0;
        if (!json_ok) std::fprintf(stderr, "strategies.json: %s\n", error);
    }
    ~App() { adc_free(arcade); adc_reset(); }

    /** Everything on the screen comes from the snapshot in `screen`, which follows the window by itself. */
    void follow() {
        apply_settings();
        adg_window_follow_raylib(&screen);
    }
    /** A size that is not the one of the window, for --check. */
    void measure(float width_px, float height_px) {
        apply_settings();
        adg_window_update(&screen, width_px, height_px, 1, 96);
    }

    void draw(GLuint fbo, float seconds) {
        clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        ClearBackground(Background);
        if (page == Page::Upscaling) {
            // Raw OpenGL between two raylib batches.
            rlDrawRenderBatchActive();
            scene.present(options, fbo, static_cast<int>(width), static_cast<int>(height), seconds);
            glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            glViewport(0, 0, static_cast<int>(width), static_cast<int>(height));
            glEnable(GL_BLEND);
            glUseProgram(0);
        }
        margin = px(16);
        x = margin; y = margin;
        for (size_t i = 0; i < PageNames.size(); i++) if (button(PageNames[i], page == static_cast<Page>(i))) page = static_cast<Page>(i);
        next_row();
        switch (page) {
        case Page::Strategies: strategies(); break;
        case Page::Custom: custom(); break;
        case Page::Resize: resize(seconds); break;
        case Page::Units: units(); break;
        case Page::Text: text_page(); break;
        case Page::Window: window(); break;
        case Page::Upscaling: upscaling(); break;
        case Page::Count: break;
        }
        // The settings that change every number above.
        x = margin; y = height - margin - px(44);
        for (auto [name, value] : {std::pair{"reference 1080p", ADG_SCALE_REFERENCE}, std::pair{"content scale", ADG_SCALE_CONTENT}, std::pair{"physical dpi", ADG_SCALE_DPI}})
            if (button(name, mode == value)) mode = value;
        if (button("text -", false)) font_scale = std::max(0.8f, font_scale - 0.1f);
        if (button("text +", false)) font_scale = std::min(2.0f, font_scale + 0.1f);
    }

    Page page = Page::Strategies;
    SceneOptions options;
    Scene scene;
    adg_window screen{};
    const ad_metrics &m = screen.metrics;
    const float &width = screen.surface.width_px, &height = screen.surface.height_px;
    adg_scale_mode mode = ADG_SCALE_REFERENCE;
    float font_scale = 1;
    bool json_ok = false;

private:
    void apply_settings() {
        screen.surface.mode = mode;
        screen.surface.font_scale = font_scale;
    }
    // In reference mode the result already is in pixels; in the other two it is in dp and needs the density.
    float px(ad_real v, ad_strategy s = AD_AUTO) const { return mode == ADG_SCALE_REFERENCE ? adg_ref_px(&m, s, v) : adg_dp_to_px(&m, s, v / 2); }
    float text_px(ad_real v) const { return px(v) * static_cast<float>(m.in.font_scale); }

    float text(const char *t, float at_x, float at_y, float size, Color c) const {
        DrawTextEx(GetFontDefault(), t, {at_x, at_y}, size, size / 10, c);
        return MeasureTextEx(GetFontDefault(), t, size, size / 10).x;
    }
    void line(const std::string &t, Color c = Light, ad_real size = 20) {
        const float s = text_px(size);
        text(t.c_str(), margin, y, s, c);
        y += s * 1.3f * static_cast<float>(1 + std::count(t.begin(), t.end(), '\n'));
    }
    bool button(const char *label, bool selected) {
        const float s = text_px(20), pad = px(12), h = std::max(s + 2 * pad, px(44));
        const Vector2 size = MeasureTextEx(GetFontDefault(), label, s, s / 10);
        if (x + size.x + 2 * pad > width - margin && x > margin) { x = margin; y += h + px(6); }
        const Rectangle r{x, y, size.x + 2 * pad, h};
        DrawRectangleRec(r, selected ? Accent : Card);
        text(label, r.x + pad, r.y + (h - s) / 2, s, selected ? BLACK : Light);
        x += r.width + px(6);
        return clicked && CheckCollisionPointRec(GetMousePosition(), r);
    }
    void next_row() { x = margin; y += px(44) + text_px(20); }
    void bar(const std::string &name, const std::string &code, float size_px) {
        const float s = text_px(18);
        text(name.c_str(), margin, y, s, Light);
        const std::string value = code + TextFormat(" = %.1f px", static_cast<double>(size_px));
        text(value.c_str(), margin + (width - 2 * margin) * 0.45f, y, s, Muted);
        y += s * 1.1f;
        DrawRectangleRec({margin, y, size_px, px(8)}, Accent);
        y += px(14);
    }

    void strategies() {
        line("The same 100 units in every strategy", Warm, 26);
        for (const auto &s : Strategies) bar(s.name, std::string("100 ") + s.token, px(100, s.id));
        // Any token of the family also works as text, e.g. from a file: width, aspect ratio, split screen, text...
        for (const char *t : {"100sdpa", "100sdpi", "100hdp", "100wdp"}) {
            ad_real v = 0;
            if (ad_dimen(&m, t, &v)) bar(t, std::string("ad_dimen(\"") + t + "\")", static_cast<float>(v) * (mode == ADG_SCALE_REFERENCE ? 1.0f : static_cast<float>(m.in.density)));
        }
    }

    float custom_px(const adc_strategy *s, float v) const { return mode == ADG_SCALE_REFERENCE ? adc_dp(s, &m, v) : adc_px(s, &m, v); }
    void custom() {
        char text_[512];
        const adc_screen screen = adc_screen_from_metrics(&m);
        line("In code", Warm, 26);
        bar("arcadeHud", "adc_custom_factor(...)", custom_px(arcade, 100));
        line("In a formula", Warm, 26);
        if (const adc_strategy *f = adc_formula(Formula, text_, sizeof text_)) bar(Formula, "adc_formula(...)", custom_px(f, 100));
        line("In JSON: edit strategies.json", Warm, 26);
        for (const char *id : {"brand", "brandText", "hud"})
            if (const adc_strategy *s = adc_get(id)) bar(id, std::string("adc_get(\"") + id + "\")", custom_px(s, 100));
        if (const adc_strategy *s = adc_get("brand")) line(adc_explain(s, &screen, text_, sizeof text_), Muted, 16);
        line("Presets", Warm, 26);
        for (const char *id : {"tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText"})
            if (const adc_strategy *s = adc_get(id)) bar(id, std::string("adc_get(\"") + id + "\")", custom_px(s, 100));
    }

    void resize(float seconds) {
        line("Largest size that fits", Warm, 26);
        line("The box changes; icon, text and grid take the largest step that fits.", Muted, 18);
        clock += seconds;
        const float share = 0.6f + 0.35f * std::sin(clock);
        const Rectangle box{margin, y, (width - 2 * margin) * share, px(150)};
        const auto frame = [&](Rectangle r) { DrawRectangleLinesEx(r, std::max(1.0f, px(2)), Muted); };
        frame(box);
        struct Box { float w, h; const char *text; } room{box.width, box.height, "GAME OVER"};
        const ad_real size = ad_resize_fit(8, 400, 1, [](ad_real v, void *u) {
            const Box *b = static_cast<Box *>(u);
            const Vector2 t = MeasureTextEx(GetFontDefault(), b->text, static_cast<float>(v), static_cast<float>(v) / 10);
            return static_cast<int>(t.x <= b->w && t.y <= b->h);
        }, &room);
        text(room.text, box.x, box.y, static_cast<float>(size), Warm);
        y += box.height + px(8);
        line(TextFormat("ad_resize_fit -> text of %.0f px", static_cast<double>(size)), Muted, 18);
        Box slot{box.width / 6 - px(6), px(110), nullptr};
        const ad_real side = ad_resize_fit(8, 200, 2, [](ad_real v, void *u) {
            const Box *b = static_cast<Box *>(u);
            return static_cast<int>(v <= b->w && v <= b->h);
        }, &slot);
        for (int i = 0; i < 6; i++) frame({margin + static_cast<float>(i) * (static_cast<float>(side) + px(6)), y, static_cast<float>(side), static_cast<float>(side)});
        y += static_cast<float>(side) + px(8);
        line(TextFormat("inventory of 6: %.0f px each", static_cast<double>(side)), Muted, 18);
    }

    void units() {
        line("Physical sizes", Warm, 26);
        line(TextFormat("From the %.0f dpi that the monitor reports. Hold a ruler to the screen.", static_cast<double>(m.in.dpi)), Muted, 18);
        bar("10 mm", "ad_mm_px(10)", static_cast<float>(ad_mm_px(&m, 10)));
        bar("5 cm", "ad_cm_px(5)", static_cast<float>(ad_cm_px(&m, 5)));
        bar("1 inch", "ad_inch_px(1)", static_cast<float>(ad_inch_px(&m, 1)));
        bar("Smallest touch target (9 mm)", "adg_min_touch_px()", adg_min_touch_px(&m));
        bar("Smallest text for a TV", "adg_min_text_px(TV)", adg_min_text_px(ADG_DEVICE_TV, height, &m));
    }

    void text_page() {
        line(TextFormat("Text, at a font scale of %.1f (buttons below)", static_cast<double>(font_scale)), Warm, 26);
        const auto sample = [&](const char *t, float s) { text(t, margin, y, s, Light); y += s * 1.4f; };
        const float d = mode == ADG_SCALE_REFERENCE ? 1.0f : static_cast<float>(m.in.density) / 2;
        const int slot = AD_SLOT(AD_VAR_S, 0);
        sample("30 ssp follows the screen and the setting", static_cast<float>(ad_sp(&m, AD_SCALED, slot, 30)) * d);
        sample("30 sem ignores the setting", static_cast<float>(ad_em(&m, AD_SCALED, slot, 30)) * d);
        sample("30 assp grows more slowly on big screens", static_cast<float>(ad_sp(&m, AD_AUTO, slot, 30)) * d);
        if (const adc_strategy *s = adc_get("readableText")) sample("readableText stops at 1.3x", adc_sp(s, &m, 30) * d);
        if (const adc_strategy *s = adc_get("gameHud")) sample("gameHud ignores the setting", adc_sp(s, &m, 30) * d);
    }

    void window() {
        line("This window", Warm, 26);
        line(TextFormat("%.0f x %.0f px, %s\n%.1f x %.1f units, density %.3f, smallest width %.1f", static_cast<double>(width), static_cast<double>(height),
                        m.is_landscape ? "landscape" : "portrait", static_cast<double>(m.in.width), static_cast<double>(m.in.height),
                        static_cast<double>(m.in.density), static_cast<double>(m.sw)));
        bar("60, or 120 in landscape", "ad_pick_orientation(60, 120)", px(ad_pick_orientation(&m, 60, 120)));
        line("A 1920 x 1080 world in this window: the window is blue, the world yellow", Warm, 22);
        constexpr std::array names{"fit", "fill", "stretch", "fit width", "fit height", "expand", "integer"};
        const float cell = std::min((width - 2 * margin) / static_cast<float>(names.size()), px(220));
        const float k = cell * 0.55f / std::max(width, height);
        for (size_t i = 0; i < names.size(); i++) {
            const adg_viewport v = adg_viewport_compute(static_cast<adg_viewport_mode>(i), width, height, 1920, 1080);
            const float cx = margin + static_cast<float>(i) * cell, cy = y;
            float ax, ay, bx, by;
            adg_design_to_screen(&v, 0, 0, &ax, &ay);
            adg_design_to_screen(&v, 1920, 1080, &bx, &by);
            const Vector2 o{cx + (cell - width * k) / 2, cy + (cell - height * k) / 2};
            DrawRectangleV(o, {width * k, height * k}, Fade(Accent, 0.35f));
            DrawRectangleLinesEx({o.x + ax * k, o.y + ay * k, (bx - ax) * k, (by - ay) * k}, 2, Warm);
            text(names[i], cx, cy + cell, text_px(16), Muted);
        }
        y += cell + text_px(30);
        const adg_insets none{};
        const adg_rect safe = adg_safe_rect(width, height, &none, 0.05f), hud = adg_hud_band(&safe, 16.0f / 9.0f);
        line(TextFormat("safe area for a TV: %.0f, %.0f, %.0f x %.0f; HUD band of 16:9: %.0f wide", static_cast<double>(safe.x), static_cast<double>(safe.y),
                        static_cast<double>(safe.w), static_cast<double>(safe.h), static_cast<double>(hud.w)), Muted, 18);
        const float fov = adg_fov_for_aspect(ADG_FOV_HOR_PLUS, 60 * ADG_DEG2RAD, 16.0f / 9, width / height, 0);
        line(TextFormat("60 degrees of vertical FOV at 16:9 show %.0f horizontal degrees here", static_cast<double>(adg_hfov_from_vfov(fov, width / height) * ADG_RAD2DEG)), Muted, 18);
    }

    void upscaling() {
        for (int i = 0; i < static_cast<int>(Mode::Count); i++) if (button(mode_name(static_cast<Mode>(i)), options.mode == static_cast<Mode>(i))) options.mode = static_cast<Mode>(i);
        next_row();
        for (auto [name, q] : {std::pair{"quality", ADG_Q_QUALITY}, std::pair{"balanced", ADG_Q_BALANCED}, std::pair{"performance", ADG_Q_PERFORMANCE}})
            if (button(name, options.quality == q)) options.quality = q;
        if (button("generate frames", options.generate)) options.generate = !options.generate;
        if (button("governor", options.governor)) options.governor = !options.governor;
        next_row();
        // The HUD is drawn over the finished image, so it is sharp at any render scale.
        const float s = text_px(18);
        const Vector2 size = MeasureTextEx(GetFontDefault(), scene.status.c_str(), s, s / 10);
        DrawRectangleRec({margin, y, size.x + px(20), size.y + px(20)}, Fade(Background, 0.75f));
        text(scene.status.c_str(), margin + px(10), y + px(10), s, Light);
    }

    adc_strategy *arcade = nullptr;
    float margin = 0, x = 0, y = 0, clock = 0;
    bool clicked = false;
};

int check(App &app, const std::string &folder) {
    int failures = 0;
    const auto expect = [&](bool ok, const std::string &what) { if (!ok) { failures++; std::printf("FAIL %s\n", what.c_str()); } };
    if (!folder.empty()) std::filesystem::create_directories(folder);
    expect(app.json_ok, "strategies.json loads");
    struct Size { int w, h; const char *name; };
    for (const Size size : {Size{1920, 1080, "wide"}, Size{1080, 1920, "tall"}, Size{2560, 1080, "ultrawide"}, Size{3840, 2160, "4k"}}) {
        const RenderTexture2D canvas = LoadRenderTexture(size.w, size.h);
        app.measure(static_cast<float>(size.w), static_cast<float>(size.h));
        const auto draw = [&](const std::string &name, int frames) {
            for (int i = 0; i < frames; i++) {
                BeginTextureMode(canvas);
                app.draw(canvas.id, 1.0f / 60);
                EndTextureMode();
            }
            expect(glGetError() == GL_NO_ERROR, name + ": OpenGL error");
            Image image = LoadImageFromTexture(canvas.texture);
            ImageFlipVertical(&image);
            Color *pixels = LoadImageColors(image);
            std::set<int> colors;
            for (int i = 0; i < size.w * size.h; i += 37) colors.insert(ColorToInt(pixels[i]));
            expect(colors.size() >= 4, name + ": almost nothing was drawn");
            UnloadImageColors(pixels);
            if (!folder.empty()) expect(ExportImage(image, (folder + "/" + name + ".png").c_str()), name + ": not saved");
            UnloadImage(image);
        };
        for (int p = 0; p < static_cast<int>(Page::Upscaling); p++) {
            app.page = static_cast<Page>(p);
            draw(std::string(size.name) + "-" + PageNames[static_cast<size_t>(p)], 1);
        }
        if (size.w <= 1920) {
            app.page = Page::Upscaling;
            for (int i = 0; i < static_cast<int>(Mode::Count); i++) {
                app.options = {static_cast<Mode>(i), ADG_Q_PERFORMANCE, true, false};
                const int before = app.scene.generated;
                draw(std::string(size.name) + "-upscaling-" + std::to_string(i), 12);
                expect(app.scene.generated - before > 3, std::string(mode_name(app.options.mode)) + ": generates frames");
                expect(app.scene.error.empty(), app.scene.error);
            }
        }
        UnloadRenderTexture(canvas);
    }
    // At the reference resolution every strategy returns the design value.
    app.measure(1080, 1920);
    expect(std::fabs(adg_ref_px(&app.m, AD_SCALED, 100) - 100) < 0.01f, "100 sdp at 1080p is 100 px");
    // The real window: what is drawn follows its size without being told.
    for (const Size size : {Size{800, 600, ""}, Size{600, 1000, ""}}) {
        SetWindowSize(size.w, size.h);
        for (int i = 0; i < 100 && GetRenderWidth() != size.w; i++) { WaitTime(0.02); PollInputEvents(); } // the system takes a moment
        app.follow();
        expect(std::lround(app.width) == GetRenderWidth() && std::lround(app.height) == GetRenderHeight(), "follows the window");
        expect(std::fabs(adg_ref_px(&app.m, AD_SCALED, 108) - 60) < 0.01f, "108 sdp is 60 px in a window of 600");
    }
    std::printf("showcase: %d failures\n", failures);
    return failures ? 1 : 0;
}
} // namespace

int main(int argc, char **argv) {
    const bool checking = argc > 1 && std::strcmp(argv[1], "--check") == 0;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(checking ? FLAG_WINDOW_HIDDEN : FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "AppDimens Games");
    if (!IsWindowReady()) return 1;
    int result = 0;
    {
        App app;
        if (!app.scene.init(checking ? 60 : static_cast<float>(GetMonitorRefreshRate(GetCurrentMonitor())))) {
            std::fprintf(stderr, "%s\n", app.scene.error.c_str());
            result = 1;
        } else if (checking) {
            result = check(app, argc > 2 ? argv[2] : "");
        } else {
            while (!WindowShouldClose()) {
                app.follow();
                const float scale = app.screen.content_scale;
                BeginDrawing();
                // Everything is laid out in physical pixels: undo the scale that raylib applies on high-density screens.
                rlPushMatrix();
                rlScalef(1 / scale, 1 / scale, 1);
                SetMouseScale(scale, scale);
                app.draw(0, GetFrameTime());
                rlPopMatrix();
                EndDrawing();
            }
        }
        app.scene.shutdown();
    }
    CloseWindow();
    return result;
}
