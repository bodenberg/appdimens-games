/* Parity + behaviour tests for include/appdimens/appdimens.h (float, double, no-libm, fixed point). */
#include <stdio.h>
#include <string.h>
#include "appdimens/appdimens.h"
#include "golden.h"

/* Reference vectors come from appdimens-dynamic (IEEE-754 float32): compare at float precision. */
#define REL 3e-6
#ifdef AD_NO_LIBM
#undef REL
#define REL 3e-6
#endif

static int fails = 0, checks = 0;
static void near(double got, double want, double rel, const char *what, int a, int b) {
    double d = got - want; if (d < 0) d = -d;
    double s = want < 0 ? -want : want;
    checks++;
    if (d > rel * (s > 1 ? s : 1)) { if (fails < 20) printf("FAIL %s [%d,%d]: got %.9g want %.9g\n", what, a, b, got, want); fails++; }
}
static double fabs_(double x) { return x < 0 ? -x : x; }
#define CHECK(c) do { checks++; if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static int below(ad_real v, void *limit) { return v <= *(ad_real *)limit; }

static void resize(void) {
    /* lo, hi, step → count, last */
    static const struct { double lo, hi, step; int count; double last; } R[] = {
        {12, 20, 1, 9, 20}, {12, 20, 3, 4, 20}, {20, 12, 2, 5, 20}, {12, 20, 0, 1, 12}, {12, 20, -1, 1, 12},
        {16, 16, 1, 1, 16}, {8, 96, 0.5, 177, 96}, {5, 6, 10, 2, 6}, {0, 4095, 1, 4096, 4095}, {0, 4094.5, 1, 4096, 4094.5},
        {0, 4095.5, 1, 4096, 4095}, {0, 6000, 1, 4096, 4095}, {0, 1e20, 1e-10, 4096, 4095e-10},
    };
    ad_real out, limit;
    for (size_t i = 0; i < sizeof R / sizeof R[0]; i++) {
        const ad_resize_range r = ad_resize_steps((ad_real)R[i].lo, (ad_real)R[i].hi, (ad_real)R[i].step);
        CHECK(r.count == R[i].count);
        near(ad_resize_at(&r, r.count - 1), R[i].last, 1e-6, "resize last", (int)i, 0);
        for (int k = 1; k < r.count; k++) if (!(ad_resize_at(&r, k) > ad_resize_at(&r, k - 1))) { CHECK(!"candidates grow"); break; }
        /* the search agrees with trying every candidate */
        for (int k = -1; k <= r.count; k += r.count > 200 ? 97 : 1) {
            limit = k < 0 ? r.lo - 1 : ad_resize_at(&r, k < r.count ? k : r.count - 1) + (k < r.count ? 0 : 1);
            const int found = ad_resize_search((ad_real)R[i].lo, (ad_real)R[i].hi, (ad_real)R[i].step, below, &limit, &out);
            CHECK(found == (k >= 0) && out == (k < 0 ? 0 : ad_resize_at(&r, k < r.count ? k : r.count - 1)));
        }
    }
    limit = 1;
    CHECK(ad_resize_fit(20, 12, 1, below, &limit) == 12); /* nothing fits: the smaller end */
    limit = 6000;
    CHECK(ad_resize_fit(0, 6000, 1, below, &limit) == 4095);
}

static void physical(void) {
    ad_input in; ad_input_default(&in);
    in.width = 360; in.height = 800; in.density = (ad_real)2.75; in.dpi = 440; in.font_scale = (ad_real)1.25;
    ad_metrics m; ad_metrics_init(&m, &in);
    near(ad_mm(&m, 25), 25 / 25.4 * 160, 1e-6, "mm", 0, 0);
    near(ad_cm(&m, 2.5), 25 / 25.4 * 160, 1e-6, "cm", 0, 0);
    near(ad_mm_px(&m, 25), 25 / 25.4 * 440, 1e-6, "mm_px", 0, 0);
    near(ad_cm_px(&m, 2.5), 25 / 25.4 * 440, 1e-6, "cm_px", 0, 0);
    near(ad_inch_px(&m, 2), 880, 1e-6, "inch_px", 0, 0);
    near(ad_mm_sp(&m, 25) * m.in.font_scale, ad_mm(&m, 25), 1e-6, "mm_sp", 0, 0);
    near(ad_cm_sp(&m, 2.5) * m.in.font_scale, ad_cm(&m, 2.5), 1e-6, "cm_sp", 0, 0);
    near(ad_inch_sp(&m, 1), 128, 1e-6, "inch_sp", 0, 0);
    near(ad_radius_from_diameter(100), 50, 1e-6, "radius d", 0, 0);
    near(ad_radius_from_circumference(100), 15.915494309, 1e-6, "radius c", 0, 0);
}

static void inputs(void) {
    ad_input a; ad_input_default(&a);
    a.width = 800; a.height = 480; a.multi_window = 7;
    ad_metrics m; ad_metrics_init(&m, &a);
    ad_input_sanitize(&a);
    CHECK(ad_input_same(&a, &m.in) && a.orientation == AD_ORIENT_LANDSCAPE && a.smallest_width == 480 && a.multi_window == 1);
    a.ui_mode = AD_UI_CAR;
    CHECK(!ad_input_same(&a, &m.in));
#ifdef AD_FIXED_POINT
    { /* logarithmic is negative below 24.6 dp: the table rounds to the nearest there too */
        ad_metrics_make(&m, 16, 16, 1, 1);
        const double want = (double)m.table[AD_LOGARITHMIC][0] * 65536.0;
        CHECK(want < 0 && fabs_(m.qtable[AD_LOGARITHMIC][0] - want) <= 0.5);
    }
#endif
}

int main(void) {
    for (int c = 0; c < AD_GOLDEN_CASES; c++) {
        const ad_golden_case *g = &ad_golden[c];
        ad_input in; ad_input_default(&in);
        in.width = (ad_real)g->w; in.height = (ad_real)g->h; in.density = (ad_real)g->density;
        in.font_scale = (ad_real)g->font_scale; in.multi_window = g->mw;
        ad_metrics m;
        ad_metrics_init(&m, &in);
        for (int s = 0; s < AD_STRATEGY_COUNT; s++)
            for (int i = 0; i < AD_SLOT_COUNT; i++) near(m.table[s][i], g->f[s][i], REL, "table", s, i);
        near(ad_compute_factor_k(&m, AD_SCALED, AD_Q_SMALL_WIDTH, AD_INV_DEFAULT, 0, 1, (ad_real)0.01), g->k_scaled, REL, "k-scaled", c, 0);
        near(ad_compute_factor_k(&m, AD_AUTO, AD_Q_SMALL_WIDTH, AD_INV_DEFAULT, 0, 1, (ad_real)0.01), g->k_auto, REL, "k-auto", c, 0);
        near(ad_sdp(&m, 10), 10 * g->f[0][0], REL, "sdp", c, 0);
        near(ad_assp_a(&m, 10), 10 * g->f[1][1] * g->font_scale, REL, "assp_a", c, 0);
        near(ad_ftwdp_px(&m, 10), 10 * g->f[9][8] * g->density, REL, "ftwdp_px", c, 0);
        near(ad_hem_ia(&m, 10), 10 * g->f[0][7], REL, "hem_ia", c, 0);
#ifdef AD_FIXED_POINT
        for (int s = 0; s < AD_STRATEGY_COUNT; s++) {
            int32_t q = ad_dp_q(&m, (ad_strategy)s, 0, 100);
            double want = 100 * g->f[s][0];
            if (fabs_(q - want) > 0.5001) { printf("FAIL fixed %d %d vs %f\n", s, (int)q, want); fails++; }
            checks++;
        }
#endif
    }
    /* token parser */
    struct { const char *name; int ok, strategy, slot, kind, px; } T[] = {
        {"sdp", 1, 0, 0, 0, 0}, {"asdpa", 1, 1, 1, 0, 0}, {"hdpLw", 1, 0, AD_SLOT(AD_VAR_H_LW, 0), 0, 0},
        {"sdpPxiaPh", 1, 0, AD_SLOT(AD_VAR_S_PH, 3), 0, 1}, {"sdpPhaPx", 1, 0, AD_SLOT(AD_VAR_S_PH, 1), 0, 1},
        {"logssp", 1, 6, 0, 1, 0}, {"pwdp", 1, 2, AD_SLOT(AD_VAR_W, 0), 0, 0}, {"pwsdp", 1, 3, 0, 0, 0},
        {"dgwem", 1, 7, 8, 2, 0}, {"wspPh", 1, 0, AD_SLOT(AD_VAR_W_PH, 0), 1, 0}, {"flsdpi", 1, 10, 2, 0, 0},
        {"hdpPh", 0, 0, 0, 0, 0}, {"sdpaa", 0, 0, 0, 0, 0}, {"xdp", 0, 0, 0, 0, 0}, {"", 0, 0, 0, 0, 0},
        {"sdpPxPx", 0, 0, 0, 0, 0}, {"sdpaPhi", 0, 0, 0, 0, 0}, {"sd", 0, 0, 0, 0, 0},
    };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) {
        ad_token t; int ok = ad_parse_token(T[i].name, &t);
        checks++;
        if (ok != T[i].ok || (ok && ((int)t.strategy != T[i].strategy || t.slot != T[i].slot || (int)t.kind != T[i].kind || t.px != T[i].px))) {
            printf("FAIL token %s ok=%d s=%d slot=%d\n", T[i].name, ok, ok ? (int)t.strategy : -1, ok ? t.slot : -1); fails++;
        }
    }
    /* dimen strings, units, resize, sanitising */
    ad_metrics m; ad_metrics_make(&m, 360, 800, 3, (ad_real)1.2);
    ad_real r = 0;
    checks += 6;
    if (!ad_dimen(&m, "10sdp", &r) || fabs_(r - 12) > 1e-4) { printf("FAIL dimen sdp %f\n", (double)r); fails++; }
    if (!ad_dimen(&m, "10ssp", &r) || fabs_(r - 14.4) > 1e-4) { printf("FAIL dimen ssp\n"); fails++; }
    if (!ad_dimen(&m, "50spaceW", &r) || fabs_(r - 180) > 1e-4) { printf("FAIL dimen space\n"); fails++; }
    if (!ad_dimen(&m, "-3px", &r) || fabs_(r + 1) > 1e-5) { printf("FAIL dimen px\n"); fails++; }
    if (ad_dimen(&m, "10sdpx", &r) || ad_dimen(&m, "sdp", &r)) { printf("FAIL dimen reject\n"); fails++; }
    {
        ad_input in; ad_input_default(&in); in.width = (ad_real)-1; in.height = (ad_real)1e40; in.density = 0;
        ad_metrics z; ad_metrics_init(&z, &in);
        if (z.in.width != 0 || z.in.density != 1 || fabs_(ad_sdp(&z, 10) - 10) > 1e-5) { printf("FAIL sanitise\n"); fails++; }
    }
    resize();
    physical();
    inputs();
    printf("%s: %d checks, %d failures\n",
#if defined(AD_FIXED_POINT)
           "fixed"
#elif defined(AD_NO_LIBM)
           "no-libm"
#elif defined(AD_USE_DOUBLE)
           "double"
#else
           "float"
#endif
           , checks, fails);
    return fails != 0;
}
