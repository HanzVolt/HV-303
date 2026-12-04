/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 panel skins for the 240 x 240 screen (FM-1 and SMK-37 Elite): ORIGINAL draws the stock TB-303 panel,
 * DEVILFISH the Devil Fish panel, both adapted to the screen and branded HV-303 (no Roland mark is drawn).
 * Everything is drawn in code from tb303_skin_assets.h (two small fonts, a few wordmarks, a sine table).
 * Main loop only: the screen is painted in six 240 x 40 bands, and only the bands whose content changed
 * (sk_view_t compared field group by field group). Nothing here runs in the audio interrupt. */
#include "tb303_skin_assets.h"
#ifndef TB_CLASSIC
#define TB_CLASSIC 0                              /* v2.2: the CLASSIC skin is dropped (Hans); its painter stays in the source for reference, not built */
#endif

/* ------------------------------------------------------------------ colours */
#define SK_PANEL    RGB(214, 209, 193)   /* warm silver / cream-beige aluminium */
#define SK_STRIP    RGB(226, 222, 208)   /* top jack strip */
#define SK_GROOVE   RGB(146, 142, 132)
#define SK_INK      RGB(22, 22, 22)
#define SK_LOWER    RGB(140, 138, 132)   /* darker grey recessed keyboard panel */
#define SK_LOWER_HI RGB(176, 174, 168)
#define SK_RED      RGB(216, 40, 24)     /* panel red / orange print */
#define SK_ORANGE   RGB(236, 96, 28)
#define SK_DFPANEL  RGB(232, 232, 230)   /* Devil Fish: lighter silver sub-panel */
#define SK_DFRED    RGB(196, 18, 22)
#define SK_KNOB_HI  RGB(244, 240, 226)
#define SK_KNOB_LO  RGB(164, 158, 142)
#define SK_KNOB_RIM RGB(96, 92, 84)
#define SK_BLACK_HI RGB(86, 86, 86)
#define SK_BLACK_LO RGB(8, 8, 8)
#define SK_KEY_W    RGB(222, 220, 212)
#define SK_KEY_B    RGB(34, 34, 34)
#define SK_LED_R    RGB(255, 48, 28)
#define SK_LED_R0   RGB(92, 30, 26)
#define SK_LED_C    RGB(70, 210, 255)    /* Devil Fish: blue / cyan LEDs */
#define SK_LED_C0   RGB(26, 52, 70)
#define SK_PLATE    RGB(18, 18, 18)
#define SK_WHITE    RGB(250, 250, 246)

#define SK_BSS __attribute__((section(".bss.sk")))   /* own section: the audio globals keep their layout and code */
static int32_t sk_y0 SK_BSS, sk_y1 SK_BSS;              /* the band being painted (screen rows) */
#define SK_IN(a, b) ((int32_t)(b) > sk_y0 && (int32_t)(a) < sk_y1)

/* ------------------------------------------------------------------ pixels */
static inline uint16_t sk_mix(uint32_t a, uint32_t b, int32_t t)   /* a -> b, t 0..16 */
{
    int32_t ar = (int32_t)(a >> 11), ag = (int32_t)((a >> 5) & 63u), ab = (int32_t)(a & 31u);
    int32_t br = (int32_t)(b >> 11), bg = (int32_t)((b >> 5) & 63u), bb = (int32_t)(b & 31u);
    if (t <= 0) return (uint16_t)a;
    if (t >= 16) return (uint16_t)b;
    ar += ((br - ar) * t) >> 4; ag += ((bg - ag) * t) >> 4; ab += ((bb - ab) * t) >> 4;
    return (uint16_t)((ar << 11) | (ag << 5) | ab);
}
static inline void sk_blend(int32_t x, int32_t y, uint32_t c, int32_t a)   /* a 0..16 */
{
    uint32_t i;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || (uint32_t)y >= cv_h || a <= 0) return;
    i = (uint32_t)y * cv_w + (uint32_t)x;
    cv_px[i] = swap16(a >= 16 ? c : sk_mix(swap16(cv_px[i]), c, a));
}
#if TB_CLASSIC
__attribute__((minsize)) static uint16_t sk_shade(uint32_t c, int32_t d)          /* lighten (d > 0) / darken, d in 5-bit steps */
{
    int32_t r = (int32_t)(c >> 11) + d, g = (int32_t)((c >> 5) & 63u) + 2 * d, b = (int32_t)(c & 31u) + d;
    r = r < 0 ? 0 : r > 31 ? 31 : r; g = g < 0 ? 0 : g > 63 ? 63 : g; b = b < 0 ? 0 : b > 31 ? 31 : b;
    return (uint16_t)((r << 11) | (g << 5) | b);
}
#endif  /* TB_CLASSIC */
__attribute__((minsize)) static void sk_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { if (SK_IN(y, y + h)) cv_rect(x, y, w, h, c); }
#if TB_CLASSIC
__attribute__((minsize)) static void sk_panel(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t base)   /* brushed metal: a grain per row */
{
    int32_t r;
    for (r = y; r < y + h; r++)
        if (r >= sk_y0 && r < sk_y1) cv_rect(x, r, w, 1, sk_shade(base, SK_GRAIN[(r * 7 + x) & 63] / 2));
}
__attribute__((minsize)) static void sk_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    if (SK_IN(y0 < y1 ? y0 : y1, (y0 > y1 ? y0 : y1) + 1)) cv_line(x0, y0, x1, y1, c);
}
__attribute__((minsize)) static void sk_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    sk_fill(x, y, w, 1, c); sk_fill(x, y + h - 1, w, 1, c); sk_fill(x, y, 1, h, c); sk_fill(x + w - 1, y, 1, h, c);
}

/* ------------------------------------------------------------------ text */
__attribute__((minsize)) static int32_t sk_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    int in = SK_IN(y, y + f->h);
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        if (in)
            for (gy = 0; gy < f->h; gy++) {
                if (y + (int32_t)gy < sk_y0 || y + (int32_t)gy >= sk_y1) continue;
                for (gx = 0; gx < w; gx++) {
                    uint32_t a = gd[gy * bpr + gx / 2u];
                    a = (gx & 1u) ? (a & 15u) : (a >> 4);
                    if (a) sk_blend(x - f->pad + (int32_t)gx, y + (int32_t)gy, c, (int32_t)(a + (a >> 3)));
                }
            }
        x += f->adv[gi];
    }
    return x;
}
__attribute__((minsize)) static void sk_textc(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { sk_text(cx - text_w(f, s) / 2, y, f, s, c); }
__attribute__((minsize)) static void sk_bm(int32_t x, int32_t y, const sk_bm_t *b, uint16_t c)
{
    uint32_t gx, gy, bpr = (b->w + 1u) / 2u;
    if (!SK_IN(y, y + b->h)) return;
    for (gy = 0; gy < b->h; gy++) {
        if (y + (int32_t)gy < sk_y0 || y + (int32_t)gy >= sk_y1) continue;
        for (gx = 0; gx < b->w; gx++) {
            uint32_t a = b->d[gy * bpr + gx / 2u];
            a = (gx & 1u) ? (a & 15u) : (a >> 4);
            if (a) sk_blend(x + (int32_t)gx, y + (int32_t)gy, c, (int32_t)(a + (a >> 3)));
        }
    }
}
__attribute__((minsize)) static void sk_tri(int32_t x, int32_t y, uint16_t c)      /* the panel's small up-pointing jack mark */
{
    sk_fill(x + 2, y, 1, 1, c); sk_fill(x + 1, y + 1, 3, 1, c); sk_fill(x, y + 2, 5, 1, c);
}

#endif  /* TB_CLASSIC */
/* ------------------------------------------------------------------ shapes */
static inline int32_t sk_sin(int32_t a) { return SK_SIN[a & 255]; }
static inline int32_t sk_cos(int32_t a) { return SK_SIN[(a + 64) & 255]; }
#if TB_CLASSIC
__attribute__((minsize)) static void sk_polar(int32_t cx, int32_t cy, int32_t r, int32_t a, int32_t *x, int32_t *y)
{
    *x = cx + ((r * sk_sin(a) + 8192) >> 14);
    *y = cy - ((r * sk_cos(a) + 8192) >> 14);
}
/* an anti-aliased disc, shaded from hi (upper left) to lo (lower right); alpha a (16 = opaque) */
__attribute__((minsize)) static void sk_disc(int32_t cx, int32_t cy, int32_t r, uint16_t hi, uint16_t lo, int32_t a)
{
    int32_t rq = r * 16 + 8, r2 = rq * rq, inv = 65536 / (2 * rq), x, y;
    if (!SK_IN(cy - r - 1, cy + r + 2)) return;
    for (y = cy - r - 1; y <= cy + r + 1; y++) {
        int32_t dy = (y - cy) * 16;
        if (y < sk_y0 || y >= sk_y1) continue;
        for (x = cx - r - 1; x <= cx + r + 1; x++) {
            int32_t dx = (x - cx) * 16, d2 = dx * dx + dy * dy, cov, t;
            cov = (((r2 - d2) * inv) >> 16) + 8;
            if (cov <= 0) continue;
            if (cov > 16) cov = 16;
            t = 8 + (((dx + dy) * inv) >> 12);
            sk_blend(x, y, hi == lo ? hi : sk_mix(hi, lo, t), (cov * a) >> 4);
        }
    }
}
__attribute__((minsize)) static void sk_thick(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    sk_line(x0, y0, x1, y1, c); sk_line(x0 + 1, y0, x1 + 1, y1, c); sk_line(x0, y0 + 1, x1, y1 + 1, c);
}
/* tick ring: n ticks over the sweep (256 = a full turn), from radius r0 to r1 */
__attribute__((minsize)) static void sk_ticks(int32_t cx, int32_t cy, int32_t r0, int32_t r1, int32_t n, int32_t sweep, uint16_t c)
{
    int32_t i, x0, y0, x1, y1;
    if (!SK_IN(cy - r1 - 1, cy + r1 + 2)) return;
    for (i = 0; i < n; i++) {
        int32_t a = -sweep / 2 + (n > 1 ? i * sweep / (n - 1) : 0);
        sk_polar(cx, cy, r0, a, &x0, &y0); sk_polar(cx, cy, r1, a, &x1, &y1);
        sk_line(x0, y0, x1, y1, c);
    }
}
#endif  /* TB_CLASSIC */
__attribute__((minsize)) static int32_t sk_angle(int32_t v, int32_t lo, int32_t hi) { return hi > lo ? -96 + (v - lo) * 192 / (hi - lo) : -96; }
#if TB_CLASSIC
enum { SKK_CREAM, SKK_BLACK };
__attribute__((minsize)) static void sk_knob(int32_t cx, int32_t cy, int32_t r, int32_t a, int style)
{
    int32_t x0, y0, x1, y1;
    if (!SK_IN(cy - r - 2, cy + r + 3)) return;
    sk_disc(cx + 1, cy + 2, r, SK_INK, SK_INK, 5);                     /* drop shadow */
    if (style == SKK_CREAM) {
        sk_disc(cx, cy, r, SK_KNOB_RIM, SK_KNOB_RIM, 16);
        sk_disc(cx, cy, r - 1, SK_KNOB_HI, SK_KNOB_LO, 16);              /* skirt */
        sk_disc(cx, cy, r * 2 / 3, sk_shade(SK_KNOB_HI, 1), sk_shade(SK_KNOB_LO, 2), 16);   /* cap */
        sk_polar(cx, cy, r / 4, a, &x0, &y0); sk_polar(cx, cy, r - 1, a, &x1, &y1);
        sk_thick(x0, y0, x1, y1, SK_INK);
    } else {
        sk_disc(cx, cy, r, SK_BLACK_HI, SK_BLACK_LO, 16);
        sk_disc(cx, cy, r - 2, sk_shade(SK_BLACK_LO, 3), SK_BLACK_LO, 16);
        sk_polar(cx, cy, 1, a, &x0, &y0); sk_polar(cx, cy, r - 1, a, &x1, &y1);
        sk_line(x0, y0, x1, y1, SK_WHITE);
    }
}
__attribute__((minsize)) static void sk_btn(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t face)   /* raised rectangular button */
{
    if (!SK_IN(y, y + h + 1)) return;
    sk_fill(x + 1, y + 1, w, h, SK_INK);                               /* shadow */
    sk_fill(x, y, w, h, face);
    sk_fill(x, y, w, 1, sk_shade(face, 4)); sk_fill(x, y, 1, h, sk_shade(face, 3));
    sk_fill(x, y + h - 1, w, 1, sk_shade(face, -6)); sk_fill(x + w - 1, y, 1, h, sk_shade(face, -5));
}
__attribute__((minsize)) static void sk_led(int32_t cx, int32_t cy, int on, int df)
{
    uint16_t c = df ? SK_LED_C : SK_LED_R;
    if (on) {
        sk_disc(cx, cy, 4, c, c, 5);                                    /* glow */
        sk_disc(cx, cy, 2, sk_mix(c, SK_WHITE, 9), c, 16);
    } else
        sk_disc(cx, cy, 2, sk_shade(df ? SK_LED_C0 : SK_LED_R0, 2), df ? SK_LED_C0 : SK_LED_R0, 16);
}
/* chrome bat-handle toggle: pos 0 up, 1 centre, 2 down */
__attribute__((minsize)) static void sk_toggle(int32_t cx, int32_t cy, int pos)
{
    if (!SK_IN(cy - 9, cy + 10)) return;
    sk_disc(cx, cy, 4, RGB(250, 250, 250), RGB(110, 110, 112), 16);    /* nut */
    sk_disc(cx, cy, 2, RGB(70, 70, 72), RGB(30, 30, 30), 16);
    if (pos == 1) { sk_disc(cx, cy, 2, RGB(255, 255, 255), RGB(150, 150, 152), 16); return; }   /* lever at the viewer */
    {
        int32_t ey = pos == 0 ? cy - 7 : cy + 7;
        sk_line(cx, cy, cx, ey, RGB(200, 200, 204)); sk_line(cx + 1, cy, cx + 1, ey, RGB(120, 120, 124));
        sk_disc(cx, ey, 2, RGB(255, 255, 255), RGB(140, 140, 144), 16);
    }
}
#endif  /* TB_CLASSIC */

/* ------------------------------------------------------------------ view state */
#define SK_NONE 0xFFu
#if TB_CLASSIC
typedef struct {                          /* bands 0..1: top strip, logo, knob row, jack block */
    uint8_t model, wave, k[6], act[4];
    uint8_t pop_id; char pop[16];
} sk_top_t;
typedef struct {                          /* bands 1..3: the middle band (panel or editor plate) */
    uint8_t model, overlay, vol, mode_pos, df[9], act[4];
    uint16_t bpm;
    uint8_t pop_id; char pop[16];
    char msg[24], title[24], name[4][18], val[4][14];
    uint8_t steps[16], ncur, nplay, grid;
    uint8_t ext;                          /* v1.4: following the MIDI clock (TEMPO shows EXT and the host's tempo) */
} sk_mid_t;
#endif  /* TB_CLASSIC */
typedef struct {                          /* bands 3..5: keyboard section */
    uint8_t model;
    uint16_t keyled;
    uint8_t leds;
} sk_low_t;
enum { SKL_ACC = 1, SKL_SLD = 2, SKL_DOWN = 4, SKL_UP = 8, SKL_SECA = 16, SKL_SECB = 32, SKL_RUN = 64, SKL_NORMAL = 128 };
#if TB_CLASSIC
static sk_top_t sk_top SK_BSS, sk_top_shown SK_BSS;
static sk_mid_t sk_mid SK_BSS, sk_mid_shown SK_BSS;
#endif  /* TB_CLASSIC */
static sk_low_t sk_low SK_BSS, sk_low_shown SK_BSS;
#if TB_CLASSIC
static uint8_t sk_valid SK_BSS;

static const uint8_t SK_TOPK[6] = {TBK_TUNE, TBK_CUTOFF, TBK_RESO, TBK_ENVMOD, TBK_DECAY, TBK_ACCENT};
static const char *const SK_TOPL1[6] = {"TUNING", "CUT OFF", "RESONANCE", "ENV MOD", "DECAY", "ACCENT"};
static const char *const SK_TOPL2[6] = {0, "FREQ", 0, 0, 0, 0};
/* Devil Fish knobs and switches (order of sk_mid_t.df) */
static const uint8_t SK_DFK[9] = {TBK_DF_DRIVE, TBK_DF_NDECAY, TBK_DF_ADECAY, TBK_DF_TRACK, TBK_DF_SOFTATK, TBK_DF_SLIDE,
                                  TBK_DF_SWEEP, TBK_DF_ACCSW, TBK_DF_MUFFLER};

__attribute__((minsize)) static int sk_active(const uint8_t *act, uint8_t id) { return act[0] == id || act[1] == id || act[2] == id || act[3] == id; }
__attribute__((noinline, minsize)) static void sk_mark(int32_t cx, int32_t y)          /* "this knob is on the encoders now": a small red mark */
{
    sk_fill(cx - 3, y, 7, 2, SK_RED);
}
__attribute__((minsize)) static void sk_popbox(int32_t cx, int32_t y, const char *s)
{
    int32_t w = text_w(&SKF_S, s) + 6, x = cx - w / 2;
    if (x < 1) x = 1;
    if (x + w > 239) x = 239 - w;
    sk_fill(x, y, w, 11, SK_PLATE); sk_frame(x, y, w, 11, SK_GROOVE);
    sk_text(x + 3, y + 1, &SKF_S, s, SK_WHITE);
}

/* ------------------------------------------------------------------ painting */
__attribute__((minsize)) static void sk_saw_icon(int32_t x, int32_t y, uint16_t c)     /* two saw teeth */
{
    sk_line(x, y + 5, x + 4, y, c); sk_line(x + 4, y, x + 4, y + 5, c); sk_line(x + 4, y + 5, x + 8, y, c); sk_line(x + 8, y, x + 8, y + 5, c);
}
__attribute__((minsize)) static void sk_sq_icon(int32_t x, int32_t y, uint16_t c)      /* two square periods */
{
    sk_line(x, y + 5, x, y, c); sk_line(x, y, x + 3, y, c); sk_line(x + 3, y, x + 3, y + 5, c); sk_line(x + 3, y + 5, x + 5, y + 5, c);
    sk_line(x + 5, y + 5, x + 5, y, c); sk_line(x + 5, y, x + 8, y, c); sk_line(x + 8, y, x + 8, y + 5, c);
}
__attribute__((minsize)) static void sk_paint_top(const sk_top_t *t)
{
    int32_t i, df = t->model;
    if (SK_IN(0, 11)) {
        sk_panel(0, 0, 240, 10, SK_STRIP);
        sk_fill(0, 10, 240, 1, SK_GROOVE);
        sk_tri(3, 3, SK_INK); sk_text(10, 2, &SKF_T, "MIX IN", SK_INK);
        sk_saw_icon(44, 2, SK_INK); sk_sq_icon(56, 2, SK_INK);
        sk_fill(70, 3, 14, 5, SK_GROOVE); sk_fill(71, 4, 12, 3, SK_INK);            /* waveform slide switch */
        sk_btn(t->wave ? 77 : 71, 3, 6, 5, SK_KEY_W);
        sk_text(88, 2, &SKF_T, "WAVEFORM", SK_INK);
        sk_tri(126, 3, SK_INK); sk_text(133, 2, &SKF_T, "SYNC IN", SK_INK);
    }
    if (SK_IN(11, 76)) {
        sk_panel(0, 11, 240, 64, SK_PANEL);
        sk_fill(0, 75, 240, 1, SK_GROOVE);
        sk_bm(4, 14, &SKW_HV, SK_INK);                                              /* HV-303 where the maker's mark sits */
        sk_fill(181, 13, 1, 60, SK_GROOVE); sk_fill(182, 13, 1, 60, sk_shade(SK_PANEL, 3));
        for (i = 0; i < 6; i++) {
            int32_t cx = 15 + i * 30;
            if (SK_TOPL2[i]) { sk_textc(cx, 27, &SKF_T, SK_TOPL1[i], SK_INK); sk_textc(cx, 34, &SKF_T, SK_TOPL2[i], SK_INK); }
            else sk_textc(cx, 34, &SKF_T, SK_TOPL1[i], SK_INK);
            sk_ticks(cx, 54, 11, 13, 11, 192, SK_INK);
            sk_knob(cx, 54, 9, sk_angle(t->k[i], 0, 127), SKK_CREAM);
            if (sk_active(t->act, SK_TOPK[i])) sk_mark(cx, 69);
        }
        if (!df) {
            sk_tri(186, 15, SK_INK); sk_text(193, 14, &SKF_T, "CV", SK_INK);
            sk_tri(208, 15, SK_INK); sk_text(215, 14, &SKF_T, "GATE", SK_INK);
            sk_tri(186, 24, SK_INK); sk_text(193, 23, &SKF_T, "HEADPHONE", SK_INK);
            sk_tri(186, 33, SK_INK); sk_text(193, 32, &SKF_T, "OUTPUT", SK_INK);
            sk_tri(214, 33, SK_INK); sk_text(221, 32, &SKF_T, "DC 9V", SK_INK);
            sk_bm(185, 50, &SKW_BASSLINE, SK_INK);
        } else {
            sk_text(186, 13, &SKF_T, "CV Gate Accent", SK_INK);
            sk_text(186, 21, &SKF_T, "Filter Out & FM In", SK_INK);
            sk_text(186, 29, &SKF_T, "Audio Out", SK_INK);
            sk_text(186, 37, &SKF_T, "DC 9V Power", SK_INK);
            sk_bm(185, 47, &SKW_DEVIL, SK_DFRED);
            sk_bm(186, 61, &SKW_DFBL, SK_INK);
        }
        if (t->pop_id != SK_NONE)
            for (i = 0; i < 6; i++)
                if (SK_TOPK[i] == t->pop_id) sk_popbox(15 + i * 30, 64, t->pop);
    }
}
/* TEMPO, TRACK PATT.GROUP and MODE (both skins; the Devil Fish one is narrower) */
__attribute__((minsize)) static void sk_paint_mid_left(const sk_mid_t *m)
{
    int df = m->model;
    int32_t tx = df ? 19 : 24, tr = df ? 11 : 13, gx = df ? 57 : 70, mx = df ? 87 : 114, sr = df ? 6 : 8, cy = 112;
    static const int8_t MODE_A[4] = {-80, -28, 28, 80};
    if (m->ext) {                                   /* v1.4: the MIDI clock leads: EXT, red, in TEMPO's place */
        int32_t w = text_w(&SKF_T, "EXT") + 4;
        sk_fill(tx - w / 2, 78, w, 8, SK_RED);
        sk_textc(tx, 79, &SKF_T, "EXT", SK_WHITE);
    } else sk_textc(tx, 79, &SKF_T, "TEMPO", SK_INK);
    sk_ticks(tx, 108, tr + 2, tr + 4, 11, 192, SK_INK);
    sk_knob(tx, 108, tr, sk_angle(m->bpm, 40, 300), SKK_CREAM);
    sk_text(tx - tr - 3, 126, &SKF_T, "SLOW", SK_INK);
    sk_text(tx + tr - 10, 126, &SKF_T, "FAST", SK_INK);
    if (df) sk_disc(36, 84, 3, RGB(255, 90, 80), SK_DFRED, 16);                 /* the Devil Fish's red button by TEMPO */
    /* TRACK PATT.GROUP: 1..7 on the left, I..IV on the right; this firmware has one group (I) of 16 patterns */
    {
        int32_t w = text_w(&SKF_T, "TRACK") + 4;
        sk_fill(gx - w / 2, 78, w, 8, SK_INK);
        sk_textc(gx, 79, &SKF_T, "TRACK", SK_PANEL);
        sk_textc(gx, 87, &SKF_T, "PATT.GROUP", SK_INK);
        sk_ticks(gx, cy, sr + 2, sr + 4, 11, 192, SK_INK);
        sk_text(gx - sr - 7, cy + sr - 1, &SKF_T, "1", SK_INK); sk_text(gx - sr - 7, cy - sr - 3, &SKF_T, "7", SK_INK);
        sk_text(gx + sr + 4, cy - sr - 3, &SKF_T, "I", SK_INK); sk_text(gx + sr + 3, cy + sr - 1, &SKF_T, "IV", SK_INK);
        sk_knob(gx, cy, sr, 16, SKK_CREAM);
    }
    sk_textc(mx, 79, &SKF_T, "MODE", SK_INK);
    {
        int32_t i, x, y;
        for (i = 0; i < 4; i++) { sk_polar(mx, cy, sr + 3, MODE_A[i], &x, &y); sk_fill(x, y, 1, 1, SK_INK); sk_polar(mx, cy, sr + 4, MODE_A[i], &x, &y); sk_fill(x, y, 1, 1, SK_INK); }
        if (!df) {
            sk_text(mx - sr - 21, cy - 1, &SKF_T, "WRITE", SK_INK); sk_text(mx - sr - 15, cy - 10, &SKF_T, "PLAY", SK_INK);
            sk_text(mx + sr + 4, cy - 10, &SKF_T, "PLAY", SK_INK); sk_text(mx + sr + 4, cy - 1, &SKF_T, "WRITE", SK_INK);
            sk_text(mx - sr - 18, cy + 9, &SKF_T, "TRACK", SK_INK); sk_text(mx + sr - 2, cy + 9, &SKF_T, "PATTERN", SK_INK);
        } else {                                    /* (narrow: the initials, W / P) */
            sk_text(mx - sr - 6, cy - 1, &SKF_T, "W", SK_INK); sk_text(mx - sr - 5, cy - 10, &SKF_T, "P", SK_INK);
            sk_text(mx + sr + 3, cy - 10, &SKF_T, "P", SK_INK); sk_text(mx + sr + 3, cy - 1, &SKF_T, "W", SK_INK);
            sk_textc(mx, cy + 11, &SKF_T, "TR  PAT", SK_INK);
        }
        sk_knob(mx, cy, sr, MODE_A[m->mode_pos & 3], SKK_CREAM);
    }
}
__attribute__((minsize)) static void sk_paint_mid_stock(const sk_mid_t *m)
{
    sk_bm(150, 92, &SKW_HVMID, SK_INK);                                          /* v1.6: HV-303 (was TB-303) */
    sk_bm(143, 106, &SKW_CC, SK_INK);
    sk_fill(144, 114, 62, 1, SK_INK);
    sk_textc(222, 79, &SKF_T, "VOLUME", SK_INK);
    sk_ticks(222, 106, 13, 15, 11, 192, SK_INK);
    sk_knob(222, 106, 11, sk_angle(m->vol, 0, 127), SKK_CREAM);
    sk_text(203, 122, &SKF_T, "OFF", SK_INK); sk_text(228, 122, &SKF_T, "MAX", SK_INK);
    sk_textc(222, 130, &SKF_T, "POWER SW", SK_INK);
}
__attribute__((minsize)) static void sk_dfknob(int32_t cx, int32_t cy, const char *l1, const char *l2, int32_t v, int act)
{
    if (l2) { sk_textc(cx, cy - 20, &SKF_T, l1, SK_INK); sk_textc(cx, cy - 14, &SKF_T, l2, SK_INK); }
    else sk_textc(cx, cy - 14, &SKF_T, l1, SK_INK);
    sk_ticks(cx, cy, 7, 8, 9, 192, SK_INK);                                        /* 0..8 scale */
    sk_knob(cx, cy, 5, sk_angle(v, 0, 127), SKK_BLACK);
    if (act) sk_fill(cx + 6, cy + 5, 2, 2, SK_RED);                                /* (active: a red dot) */
}
__attribute__((minsize)) static void sk_dftoggle(int32_t cx, int32_t cy, const char *l, const char *l2, const char *top, const char *bot, int pos, int act)
{
    if (l2) { sk_textc(cx, cy - 20, &SKF_T, l, SK_INK); sk_textc(cx, cy - 14, &SKF_T, l2, SK_INK); }
    else sk_textc(cx, cy - 14, &SKF_T, l, SK_INK);
    if (top) sk_text(cx + 6, cy - 7, &SKF_T, top, SK_INK);
    if (bot) sk_text(cx + 6, cy + 2, &SKF_T, bot, SK_INK);
    sk_toggle(cx, cy, pos);
    if (act) sk_fill(cx + 4, cy + 6, 2, 2, SK_RED);
}
__attribute__((minsize)) static void sk_paint_mid_df(const sk_mid_t *m)
{
    static const char *const L1[5] = {"Over", "Normal", "Accent", "Filter", "Soft"}, *const L2[5] = {"drive", "Decay", "Decay", "Tracking", "Attack"};
    int32_t i, x0 = 103;
    if (SK_IN(76, 142)) {
        sk_panel(x0, 77, 239 - x0, 64, SK_DFPANEL);
        sk_frame(x0, 77, 239 - x0, 64, SK_GROOVE);
    }
    for (i = 0; i < 5; i++) sk_dfknob(116 + i * 23, 97, L1[i], L2[i], m->df[i], sk_active(m->act, SK_DFK[i]));
    sk_textc(229, 80, &SKF_T, "Accent", SK_INK);
    sk_disc(229, 93, 5, RGB(255, 96, 86), SK_DFRED, 16);                           /* red round Accent button */
    sk_dfknob(116, 125, "Slide", "Time", m->df[5], sk_active(m->act, TBK_DF_SLIDE));
    /* Sweep Speed: FAST up / NORM centre / SLOW down (value 0 FAST, 1 NORMAL, 2 SLOW) */
    sk_dftoggle(137, 125, "Sweep", "Speed", "F", "S", m->df[6] % 3u, sk_active(m->act, TBK_DF_SWEEP));
    /* Hi Resonance (ACC SW / HI RES 0..2): 2 up, 1 centre, 0 down */
    sk_dftoggle(158, 125, "Hi", "Res", "2", "0", 2 - m->df[7] % 3u, sk_active(m->act, TBK_DF_ACCSW));
    sk_dfknob(179, 125, "Filter", "FM", 0, 0);                                     /* (filter FM is not modelled: 0) */
    sk_dftoggle(200, 125, "Muffler", 0, "2", "0", 2 - m->df[8] % 3u, sk_active(m->act, TBK_DF_MUFFLER));
    sk_textc(225, 103, &SKF_T, "Volume", SK_INK);
    sk_ticks(225, 120, 12, 13, 9, 192, SK_INK);
    sk_knob(225, 120, 10, sk_angle(m->vol, 0, 127), SKK_CREAM);
    sk_textc(225, 134, &SKF_T, "Power Off", SK_INK);
    sk_bm(x0 + 3, 133, &SKW_HVSERIF, SK_DFRED);                                    /* HV-303 in place of the maker's line */
}
__attribute__((minsize)) static void sk_paint_plate(const sk_mid_t *m)      /* an editor page: a black label plate over the middle band */
{
    int32_t i;
    sk_fill(2, 77, 236, 64, SK_PLATE);
    sk_frame(2, 77, 236, 64, SK_GROOVE);
    sk_text(7, 79, &SKF_S, m->title, SK_ORANGE);
    for (i = 0; i < 4; i++) {
        int32_t x = 7 + (i & 1) * 116, y = 91 + (i >> 1) * 20;
        if (!m->name[i][0]) continue;
        sk_text(x, y, &SKF_T, m->name[i], RGB(190, 188, 180));
        sk_text(x, y + 7, &SKF_S, m->val[i], SK_WHITE);
    }
    if (m->grid) {                                  /* the 16 steps: note / tie / rest, accent, slide */
        for (i = 0; i < 16; i++) {
            int32_t x = 8 + i * 14, y = 131;
            uint8_t s = m->steps[i];
            uint16_t c = (s & 0x80u) ? RGB(60, 60, 60) : (s & 3u) == 1u ? SK_KEY_W : (s & 3u) == 2u ? RGB(150, 150, 150) : RGB(80, 80, 80);
            sk_fill(x, y, 12, 6, c);
            if (s & 4u) sk_fill(x, y, 12, 2, SK_RED);
            if (s & 8u) sk_fill(x + 9, y + 2, 5, 2, SK_ORANGE);
            if ((uint32_t)i == m->nplay) sk_fill(x, y + 7, 12, 1, SK_LED_R);
            if ((uint32_t)i == m->ncur) sk_frame(x - 1, y - 1, 14, 8, SK_WHITE);
        }
    }
}
__attribute__((noinline, minsize)) static void sk_paint_mid(const sk_mid_t *m)
{
    if (!SK_IN(76, 142)) return;
    sk_panel(0, 76, 240, 66, SK_PANEL);
    if (m->overlay) sk_paint_plate(m);
    else {
        sk_paint_mid_left(m);
        if (m->model) sk_paint_mid_df(m); else sk_paint_mid_stock(m);
        if (m->pop_id != SK_NONE) {
            int32_t i;
            if (m->pop_id == TBX_TEMPO) sk_popbox(m->model ? 22 : 26, 124, m->pop);
            else if (m->pop_id == TBK_VOLUME) sk_popbox(m->model ? 220 : 222, 124, m->pop);
            else for (i = 0; i < 9; i++)
                if (m->model && SK_DFK[i] == m->pop_id) sk_popbox(i < 5 ? 116 + i * 23 : i == 5 ? 116 : i == 6 ? 137 : i == 7 ? 158 : 200, i < 5 ? 105 : 108, m->pop);
        }
    }
    if (m->msg[0]) {
        int32_t w = text_w(&SKF_S, m->msg) + 10;
        sk_fill(120 - w / 2, 100, w, 14, SK_PLATE); sk_frame(120 - w / 2, 100, w, 14, SK_ORANGE);
        sk_textc(120, 102, &SKF_S, m->msg, SK_WHITE);
    }
}
#endif  /* TB_CLASSIC */
/* the keyboard section: one octave, its LEDs, the left column and TIME MODE */
static const uint8_t SK_WHITE_SEMI[8] = {0, 2, 4, 5, 7, 9, 11, 12};
#if TB_CLASSIC
static const uint8_t SK_BLACK_SEMI[5] = {1, 3, 6, 8, 10};
static const uint8_t SK_BLACK_POS[5] = {0, 1, 3, 4, 5};         /* the black key sits right of this white key */
__attribute__((minsize)) static void sk_paint_low(const sk_low_t *l)
{
    static const char *const NN[13] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C"};
    int df = l->model;
    int32_t i, kx = 74;
    if (!SK_IN(142, 240)) return;
    sk_panel(0, 142, 240, 98, SK_LOWER);
    sk_fill(0, 142, 240, 1, RGB(60, 58, 54)); sk_fill(0, 143, 240, 1, RGB(104, 102, 96));   /* the recess edge */
    /* left column */
    sk_text(4, 146, &SKF_T, "D.C. BAR RESET", SK_INK);
    sk_text(4, 154, &SKF_T, "PATTERN CLEAR", SK_INK);
    sk_btn(6, 162, 18, 7, SK_KEY_W);
    sk_text(4, 173, &SKF_T, "RUN", SK_INK); sk_led(23, 176, (l->leds & SKL_RUN) != 0, df); sk_text(28, 173, &SKF_T, "BATTERY", SK_INK);
    sk_btn(4, 182, 40, 18, SK_KEY_W);
    sk_textc(24, 188, &SKF_T, "RUN/STOP", SK_INK);
    sk_text(4, 205, &SKF_T, "FUNCTION", SK_INK);
    sk_btn(6, 213, 18, 8, SK_KEY_W);
    sk_led(31, 217, (l->leds & SKL_NORMAL) != 0, df);
    sk_text(4, 225, &SKF_T, "NORMAL MODE", SK_INK);
    sk_text(4, 232, &SKF_T, "BAR", SK_INK);
    /* PITCH MODE on its black plate */
    sk_fill(50, 146, 21, 52, SK_PLATE);
    sk_textc(60, 149, &SKF_T, "PITCH", SK_WHITE); sk_textc(60, 156, &SKF_T, "MODE", SK_WHITE);
    sk_btn(53, 170, 15, 9, SK_KEY_W);
    sk_text(48, 202, &SKF_T, "PATTERN", SK_ORANGE);
    sk_text(45, 212, &SKF_T, "SELECTOR", SK_INK);
    /* note names, LEDs, keys */
    for (i = 0; i < 13; i++) {
        int32_t w, x;
        int black = NN[i][1] == '#';
        if (black) { int32_t j; for (j = 0; j < 5; j++) if (SK_BLACK_SEMI[j] == i) break; x = kx + SK_BLACK_POS[j] * 14 + 13; }
        else { int32_t j; for (j = 0; j < 8; j++) if (SK_WHITE_SEMI[j] == i) break; x = kx + j * 14 + 6; }
        w = text_w(&SKF_T, NN[i]);
        sk_text(x - w / 2 + 1, black ? 146 : 173, &SKF_T, NN[i], SK_INK);
        sk_led(x, black ? 155 : 182, (l->keyled >> i) & 1u, df);
    }
    for (i = 0; i < 8; i++) {                                     /* white keys: square silver buttons */
        char d[2] = {(char)('1' + i), 0};
        int32_t x = kx + i * 14;
        sk_btn(x, 187, 12, 12, SK_KEY_W);
        sk_textc(x + 7, 202, &SKF_T, d, SK_ORANGE);
        sk_fill(x, 211, 12, 9, SK_PLATE);
        sk_textc(x + 7, 212, &SKF_T, d, SK_WHITE);
    }
    for (i = 0; i < 5; i++) {                                     /* black keys: raised black buttons */
        int32_t x = kx + SK_BLACK_POS[i] * 14 + 8;
        sk_btn(x, 160, 10, 12, SK_KEY_B);
    }
    sk_fill(kx + 7, 222, 13, 9, SK_PLATE); sk_textc(kx + 14, 223, &SKF_T, "DEL", SK_WHITE);
    sk_fill(kx + 21, 222, 13, 9, SK_PLATE); sk_textc(kx + 28, 223, &SKF_T, "INS", SK_WHITE);
    /* TIME MODE */
    sk_fill(188, 145, 1, 90, RGB(110, 108, 102));
    sk_text(193, 146, &SKF_T, "TIME MODE", SK_INK);
    {
        static const char *const BL[4] = {"STEP", "UP", "ACCENT", "SLIDE"}, *const BS[4] = {"(DOWN)", "(TRANSP.)", 0, 0},
                          *const RN[4] = {"9", "0", "100", "200"};
        static const uint8_t BIT[4] = {SKL_DOWN, SKL_UP, SKL_ACC, SKL_SLD};
        for (i = 0; i < 4; i++) {
            int32_t x = 191 + (i & 1) * 23, y = i < 2 ? 152 : 182;
            sk_text(x, y, &SKF_T, BL[i], SK_INK);
            if (BS[i]) sk_text(x, y + 6, &SKF_T, BS[i], SK_INK);
            sk_btn(x, y + (BS[i] ? 13 : 7), 12, 7, SK_KEY_W);
            sk_led(x + 17, y + (BS[i] ? 16 : 10), (l->leds & BIT[i]) != 0, df);
            sk_text(x + 1, y + (BS[i] ? 21 : 15), &SKF_T, RN[i], SK_RED);
        }
    }
    sk_led(194, 207, (l->leds & SKL_SECA) != 0, df);
    sk_textc(215, 204, &SKF_T, "A PATT.SECT. B", SK_RED);
    sk_led(236, 207, (l->leds & SKL_SECB) != 0, df);
    sk_text(192, 214, &SKF_T, "BACK", SK_INK);
    sk_btn(192, 222, 14, 8, SK_KEY_W);
    sk_btn(211, 213, 26, 17, SK_KEY_W);
    sk_textc(224, 215, &SKF_T, "WRITE/", SK_INK); sk_textc(224, 222, &SKF_T, "NEXT", SK_INK);
    sk_textc(224, 232, &SKF_T, "TAP", SK_INK);
}

/* paint the bands in mask (bit b = rows 40b .. 40b+39) */
__attribute__((minsize)) static void sk_paint_bands(uint32_t mask)
{
    uint32_t b;
    for (b = 0; b < 6u; b++) {
        if (!(mask & (1u << b))) continue;
        sk_y0 = (int32_t)b * 40; sk_y1 = sk_y0 + 40;
        cv_begin(240, 40, SK_PANEL);
        cv_oy = -sk_y0;
        sk_paint_top(&sk_top);
        sk_paint_mid(&sk_mid);
        sk_paint_low(&sk_low);
        cv_oy = 0;
        cv_blit(0, (uint32_t)sk_y0);
    }
}
/* compare with what was last painted; repaint the changed bands, at most two per call (a band is a 19 KB
   transfer, ~13 ms at 12 MHz) so the main loop keeps serving keys and MIDI between bands */
static uint32_t sk_pending SK_BSS;
__attribute__((minsize)) static void sk_present(void)
{
    uint32_t b, n = 0;
    if (!sk_valid || memcmp(&sk_top, &sk_top_shown, sizeof sk_top)) sk_pending |= 0x03u;
    if (!sk_valid || memcmp(&sk_mid, &sk_mid_shown, sizeof sk_mid)) sk_pending |= 0x0Eu;
    if (!sk_valid || memcmp(&sk_low, &sk_low_shown, sizeof sk_low)) sk_pending |= 0x38u;
    sk_top_shown = sk_top; sk_mid_shown = sk_mid; sk_low_shown = sk_low; sk_valid = 1;
    for (b = 0; b < 6u && n < 2u; b++)
        if (sk_pending & (1u << b)) { sk_paint_bands(1u << b); sk_pending &= ~(1u << b); n++; }
}
#endif  /* TB_CLASSIC */
