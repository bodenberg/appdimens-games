/* appdimens_custom.h: the cross-platform 540-case fixture (Kotlin reference engine) + API behaviour. */
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Counts the live blocks, and fails from the allocation number `fail_at` on (0 = never). */
static long live_blocks = 0, allocations = 0, fail_at = 0;
static void *test_malloc(size_t n) {
    void *p;
    if (fail_at && ++allocations >= fail_at) return NULL;
    p = malloc(n);
    if (p) live_blocks++;
    return p;
}
static void test_free(void *p) { if (p) live_blocks--; free(p); }
#define ADC_MALLOC(n) test_malloc(n)
#define ADC_FREE(p) test_free(p)
#define ADC_IMPLEMENTATION
#include "appdimens_custom.h"
#include "custom_fixture.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK(%s)\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static int close_to(double want, double got, double tol) {
    double m = fabs(want) > 1.0 ? fabs(want) : 1.0;
    return fabs(want - got) <= tol * m;
}

static double product_fn(const adc_screen *s, void *user) {
    double f = s->width / 360.0; (void)user;
    return f < 0.85 ? 0.85 : (f > 1.8 ? 1.8 : f);
}
static double hud_fn(double base, const adc_screen *s, void *user) { (void)user; return base * pow(s->smallest_width / 360.0, 0.8); }

static void fixture(void) {
    char err[256] = {0};
    int ok = adc_load_json(ADC_FIX_DOC, err, sizeof err), bad = 0, i;
    if (!ok) { fprintf(stderr, "load: %s\n", err); fails++; return; }
    CHECK(adc_default() == adc_get("brand"));
    for (i = 0; i < ADC_FIX_COUNT; i++) {
        const adc_fix_case *c = &ADC_FIX_CASES[i];
        const adc_strategy *s = adc_get(c->strategy);
        adc_resolved r;
        char rules[256] = {0};
        unsigned k;
        if (!s) { fprintf(stderr, "missing %s\n", c->strategy); bad++; continue; }
        adc_resolve(s, &ADC_FIX_SCREENS[c->screen], &r);
        for (k = 0; k < r.rule_count && k < 32; k++) {
            if (r.applied_rules & (1u << k)) {
                if (rules[0]) strcat(rules, ",");
                strcat(rules, adc_rule_name(r.strategy, k));
            }
        }
        if (!close_to(c->factor, r.factor, ADC_FIX_TOL) || !close_to(c->dp, adc_scale(&r, c->base), ADC_FIX_TOL) ||
            !close_to(c->sp_dp, adc_scale_sp_dp(&r, c->base), ADC_FIX_TOL) || strcmp(rules, c->rules) != 0) {
            if (bad < 10)
                fprintf(stderr, "case %d %s/%d base=%g: factor %g/%g dp %g/%g sp %g/%g rules '%s'/'%s'\n", i, c->strategy,
                        c->screen, c->base, c->factor, r.factor, c->dp, adc_scale(&r, c->base), c->sp_dp,
                        adc_scale_sp_dp(&r, c->base), c->rules, rules);
            bad++;
        }
    }
    if (bad) { fprintf(stderr, "fixture: %d/%d cases differ\n", bad, ADC_FIX_COUNT); fails++; }
    else printf("fixture: %d/%d cases match\n", ADC_FIX_COUNT, ADC_FIX_COUNT);
}

static void api(void) {
    char err[256] = {0};
    adc_screen s = adc_screen_make(720, 1280, 2, 1, ADC_TABLET);
    adc_resolved r;
    adc_strategy *f, *f2, *p, *h;
    p = adc_custom_factor("product", product_fn, NULL);
    adc_resolve(p, &s, &r);
    CHECK(close_to(18.0, adc_scale(&r, 10), 1e-9));
    adc_free(p);
    h = adc_custom_formula("hud", hud_fn, NULL);
    adc_resolve(h, &s, &r);
    CHECK(close_to(16 * pow(2.0, 0.8), adc_scale(&r, 16), 1e-9));
    adc_free(h);
    f = adc_formula("base * pow(sw / 360, 0.8)", err, sizeof err);
    f2 = adc_formula("base * pow(sw / 360, 0.8)", err, sizeof err);
    CHECK(f && f == f2);
    adc_resolve(f, &s, &r);
    CHECK(close_to(16 * pow(2.0, 0.8), adc_scale(&r, 16), 1e-6));
    CHECK(adc_formula("base * (", err, sizeof err) == NULL && err[0]);
    err[0] = 0;
    CHECK(!adc_load_json("{\"version\":1,\"strategies\":[{\"id\":\"x\",\"clamp\":5}]}", err, sizeof err) && err[0]);
    CHECK(adc_get("x") == NULL);
    CHECK(adc_get("scaled") && adc_get("gameHud") && adc_get("tvSafe"));
    {
        ad_input in; ad_input_default(&in);
        ad_metrics m;
        in.width = 360; in.height = 640; in.density = 3;
        ad_metrics_init(&m, &in);
        CHECK(close_to(16.0, adc_dp(adc_get("scaled"), &m, 16) * 300.0 / 360.0, 1e-5));
        CHECK(close_to(adc_dp(adc_get("scaled"), &m, 16) * 3, adc_px(adc_get("scaled"), &m, 16), 1e-5));
    }
    {
        char buf[256];
        adc_explain(adc_get("tvSafe"), &s, buf, sizeof buf);
        CHECK(strlen(buf) > 10);
    }
    adc_reset();
}

static int loads(const char *json) { char err[256]; return adc_load_json(json, err, sizeof err); }
static double value(const adc_strategy *s, double base) {
    const adc_screen screen = adc_screen_make(600, 900, 1, 1, ADC_TABLET);
    adc_resolved r;
    adc_resolve(s, &screen, &r);
    return adc_scale(&r, base);
}
static double formula(const char *text) {
    char err[256];
    const adc_strategy *s = adc_formula(text, err, sizeof err);
    return s ? value(s, 1) : -1e9;
}

static void ids(void) {
    CHECK(!loads("[{\"id\":\"\"}]") && !loads("[{\"id\":\" \\t\\n\"}]") && !loads("[{\"id\":\"\\u00a0\\u2003\\u3000\"}]"));
    CHECK(loads("[{\"id\":\" a \"},{\"id\":\"\\u00e7\"}]") && adc_get(" a ") && adc_get("\xC3\xA7"));
    CHECK(loads("[{\"id\":\"\\ud83d\\ude00\"}]") && adc_get("\xF0\x9F\x98\x80")); /* one character, not two surrogates */
    CHECK(!adc_custom_factor(" ", product_fn, NULL) && !adc_custom_formula("", hud_fn, NULL));
    adc_reset();
}

static void numbers(void) {
    static const char *const comma[] = {"pt_BR.UTF-8", "de_DE.UTF-8", "pt_BR", "de_DE", "German_Germany.1252"};
    size_t k = 0;
    int pass;
    for (pass = 0; pass < 2; pass++) {
        CHECK(loads("[{\"id\":\"n\",\"multiplier\":0.75},{\"id\":\"e\",\"multiplier\":-1.5E-1}]"));
        CHECK(adc_get("n") && close_to(24, value(adc_get("n"), 16), 1e-6));
        CHECK(adc_get("e") && close_to(-4.8, value(adc_get("e"), 16), 1e-6));
        CHECK(close_to(0.8, formula("base * .8"), 1e-12) && close_to(1234.5, formula("1.2345e3"), 1e-12));
        CHECK(close_to(0.1, formula("0.1000000000000000000000000000000000000000001"), 1e-15));
        CHECK(close_to(1e25, formula("10000000000000000000000000"), 1e-12) && formula("1e-320") > 0 && formula("1e-999") == 0);
        CHECK(formula("1.2.3") == -1e9 && formula(".") == -1e9 && formula("1e") == -1e9 && formula("0x10") == -1e9);
        CHECK(!loads("[{\"id\":\"n\",\"multiplier\":1e999}]") && !loads("[{\"id\":\"n\",\"multiplier\":-inf}]") && !loads("[{\"id\":\"n\",\"multiplier\":0,5}]"));
        CHECK(adc_get("compactFirst") != NULL); /* the presets are JSON too */
        adc_reset();
        /* again as in an application that follows the user's language, with a decimal comma */
        while (k < sizeof comma / sizeof comma[0] && !setlocale(LC_ALL, comma[k])) k++;
        if (k == sizeof comma / sizeof comma[0]) { puts("no locale with a decimal comma here"); break; }
    }
    setlocale(LC_ALL, "C");
}

static void expressions(void) {
    char text[4096] = "min(9";
    int i;
    for (i = 0; i < 99; i++) strcat(text, i == 98 ? ",1" : ",9");
    strcat(text, ")");
    CHECK(formula(text) == 1); /* any number of arguments */
    CHECK(formula("max(1, 5, 3)") == 5 && formula("clamp(7, 1, 3)") == 3 && formula("lerp(2, 4, 0.5)") == 3 && formula("step(2, 1)") == 0);
    /* deep input is an error and not a stack overflow */
    memset(text, '(', 4000); text[4000] = 0;
    CHECK(formula(text) == -1e9);
    memset(text, '-', 4000);
    CHECK(formula(text) == -1e9);
    memset(text, '[', 4000);
    CHECK(!loads(text));
    for (text[0] = 0, i = 0; i < 1000; i++) strcat(text, i ? "+1" : "1");
    CHECK(formula(text) == -1e9);
    for (text[0] = 0, i = 0; i < 200; i++) strcat(text, i ? "+1" : "1");
    CHECK(formula(text) == 200);
    for (text[0] = 0, i = 0; i < 100; i++) strcat(text, "(");
    strcat(text, "3");
    for (i = 0; i < 100; i++) strcat(text, ")");
    CHECK(formula(text) == 3);
    adc_reset();
}

static void lifetime(void) {
    char err[256];
    adc_strategy *a, *b;
    const adc_strategy *old;
    /* the first strategy may extend a later one of the same document */
    a = adc_decode_strategy("[{\"id\":\"a\",\"extends\":\"b\"},{\"id\":\"b\",\"curve\":{\"type\":\"constant\",\"factor\":3},\"formula\":\"scaled + sw\"}]", err, sizeof err);
    CHECK(a && close_to(630, value(a, 10), 1e-6));
    adc_free(a);
    /* loading an id again keeps the old object valid until adc_reset */
    CHECK(loads("[{\"id\":\"p\",\"curve\":{\"type\":\"constant\",\"factor\":2}},{\"id\":\"q\",\"extends\":\"p\"}]"));
    old = adc_get("p");
    CHECK(loads("[{\"id\":\"p\",\"curve\":{\"type\":\"constant\",\"factor\":5}}]"));
    CHECK(value(old, 1) == 2 && value(adc_get("q"), 1) == 2 && value(adc_get("p"), 1) == 5);
    /* switching between two objects of the same id, back and forth */
    a = adc_custom_factor("t", product_fn, NULL);
    b = adc_custom_factor("t", product_fn, NULL);
    CHECK(adc_register(a) && adc_register(b) && adc_register(a) && adc_register(a) && adc_get("t") == a);
    adc_unregister("t");
    adc_free(a);
    CHECK(!adc_get("t") && !adc_register(NULL));
    adc_reset();
}

static void memo(void) { /* a snapshot rebuilt in place, with the same size */
    ad_input in; ad_input_default(&in);
    ad_metrics m;
    const adc_strategy *s;
    CHECK(loads("[{\"id\":\"m\",\"rules\":[{\"when\":{\"multiWindow\":true},\"set\":{\"multiplier\":2}},"
                "{\"when\":{\"device\":\"car\"},\"set\":{\"multiplier\":3}},{\"when\":{\"orientation\":\"landscape\"},\"set\":{\"multiplier\":4}}]}]"));
    s = adc_get("m");
    in.width = 300; in.height = 533;
    ad_metrics_init(&m, &in); CHECK(close_to(10, adc_dp(s, &m, 10), 1e-6));
    in.multi_window = 1;
    ad_metrics_init(&m, &in); CHECK(close_to(20, adc_dp(s, &m, 10), 1e-6));
    in.ui_mode = AD_UI_CAR;
    ad_metrics_init(&m, &in); CHECK(close_to(30, adc_dp(s, &m, 10), 1e-6));
    in.orientation = AD_ORIENT_LANDSCAPE;
    ad_metrics_init(&m, &in); CHECK(close_to(40, adc_dp(s, &m, 10), 1e-6));
    in.smallest_width = 600;
    ad_metrics_init(&m, &in); CHECK(close_to(80, adc_dp(s, &m, 10), 1e-6));
    adc_reset();
}

/* Memory runs out at every possible point: an error is reported, nothing crashes, leaks or stays half registered. */
static void out_of_memory(void) {
    static const char *const doc = "{\"version\":1,\"default\":\"b\",\"strategies\":[{\"id\":\"a\",\"extends\":\"b\",\"rules\":[{\"when\":{\"device\":[\"tv\"]},"
        "\"set\":{\"formula\":\"max(base, sw, 3)\"}}]},{\"id\":\"b\",\"curve\":{\"type\":\"breakpoints\",\"points\":[{\"at\":1,\"factor\":1},{\"at\":2,\"factor\":2}]},"
        "\"rules\":[{\"name\":\"r\",\"when\":{},\"set\":{\"curve\":{\"type\":\"expression\",\"expression\":\"min(ratio, 2, axis)\"}}}]}]}";
    char err[256];
    long base, n;
    int ok = 0;
    adc_get("scaled"); /* the presets stay loaded */
    adc_reset();
    base = live_blocks;
    for (n = 1; !ok && n < 1000; n++) {
        adc_strategy *f, *c;
        allocations = 0; fail_at = n; err[0] = 0;
        ok = adc_load_json(doc, err, sizeof err);
        if (!ok) CHECK(strstr(err, "out of memory") && !adc_get("a") && !adc_get("b") && adc_default() == adc_get("scaled"));
        allocations = 0;
        f = adc_formula("min(base, sw, 4) * 2", err, sizeof err);
        allocations = 0;
        c = adc_custom_factor("c", product_fn, NULL);
        fail_at = 0;
        if (f) CHECK(value(f, 1) == 2);
        adc_free(c);
        adc_reset();
        CHECK(live_blocks == base);
    }
    CHECK(ok && n > 30);
}

int main(void) {
    fail_at = 1; /* no memory for the presets yet, then enough */
    CHECK(!adc_get("scaled") && !adc_default());
    fail_at = 0;
    CHECK(adc_get("scaled") && adc_default() == adc_get("scaled"));
    fixture();
    adc_reset();
    api();
    ids();
    numbers();
    expressions();
    lifetime();
    memo();
    out_of_memory();
    if (fails) { fprintf(stderr, "%d failure(s)\n", fails); return 1; }
    puts("test_custom: OK");
    return 0;
}
