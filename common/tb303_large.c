/* SPDX-License-Identifier: GPL-3.0-only */
/* v1.6: the HV-303 LARGE skin (SETUP 3/3 DISPLAY: SKIN = LARGE; CLASSIC is tb303_skin.c). The approved D2 mockups
 * (renders/panel-d2-hv303-mockups/) drawn in code: the page's four controls in a row as big silver TB-303 knobs,
 * selectors and buttons with large labels and values, the HV-303 / Computer Controlled lettering band, the
 * keyboard row (drum pages: the 16-step x0x row). DEVILFISH mode: the Devil Fish plate, its small black pots, chrome
 * toggles and MEG LEDs on DEVILFISH 1..3, and the "Devil Fish" lettering with the Gate LED in its "e".
 * Fonts and wordmarks: tb303_large_assets.h (2 bits a pixel, gen_large_assets.py). Shapes are anti-aliased here
 * (1/16 px fixed point). Same band scheme as tb303_skin.c: six 240 x 40 bands, only the changed ones repainted, at
 * most two a call, main loop only (nothing here runs in the audio interrupt). */
#include "tb303_large_assets.h"

/* ------------------------------------------------------------------ colours (the D2 mockup palette) */
#define LG_PANEL    RGB(183, 182, 177)
#define LG_PANEL_L  RGB(207, 209, 209)
#define LG_INK      RGB(24, 24, 26)
#define LG_KEYBG    RGB(211, 214, 213)
#define LG_BLK      RGB(36, 35, 35)
#define LG_BTN      RGB(163, 140, 113)
#define LG_BTN_HI   RGB(196, 184, 166)
#define LG_BTN_LO   RGB(84, 72, 58)
#define LG_CAP      RGB(176, 175, 171)
#define LG_CAP_M    RGB(192, 191, 187)
#define LG_CAP_HI   RGB(214, 213, 209)
#define LG_KNURL    RGB(122, 121, 117)
#define LG_KNURL_D  RGB(80, 79, 76)
#define LG_KNURL_L  RGB(158, 157, 152)
#define LG_COLLAR   RGB(10, 9, 4)
#define LG_WELL     RGB(150, 148, 142)
#define LG_LED_OFF  RGB(129, 14, 26)
#define LG_LED_ON   RGB(255, 40, 30)
#define LG_LED_GH   RGB(190, 30, 30)
#define LG_LED_PLAY RGB(255, 170, 90)
#define LG_PATRED   RGB(196, 92, 54)
#define LG_WHITE    RGB(242, 242, 238)
#define LG_SEAM     RGB(150, 149, 145)
#define LG_SEAM_L   RGB(140, 139, 135)
#define LG_DFPLATE  RGB(198, 193, 189)
#define LG_DFEDGE   RGB(150, 146, 142)
#define LG_DFRED    RGB(175, 60, 14)
#define LG_DFKNOB   RGB(31, 28, 24)
#define LG_DFKNOB_H RGB(70, 66, 60)
#define LG_DFKNOB_C RGB(40, 37, 33)
#define LG_DFSHADOW RGB(120, 116, 110)
#define LG_DFPTR    RGB(245, 245, 240)
#define LG_MEG_ON   RGB(242, 120, 60)
#define LG_MEG_OFF  RGB(120, 120, 118)
#define LG_GATE_ON  RGB(255, 214, 90)
#define LG_CHROME   RGB(205, 205, 200)
#define LG_CHROME_D RGB(120, 120, 115)
#define LG_NUT_IN   RGB(170, 170, 165)
#define LG_POPNAME  RGB(190, 188, 180)

/* ------------------------------------------------------------------ shapes (coordinates in 1/16 px) */
__attribute__((minsize)) static uint32_t lg_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}
__attribute__((minsize)) static int32_t lg_ov(int32_t a0, int32_t a1, int32_t b0, int32_t b1)   /* overlap of [a0,a1) and [b0,b1), 0..16 */
{
    int32_t lo = a0 > b0 ? a0 : b0, hi = a1 < b1 ? a1 : b1;
    return hi > lo ? hi - lo : 0;
}
__attribute__((minsize)) static int lg_rows(int32_t *y0, int32_t *y1)            /* clip pixel rows [y0, y1] to the band; 0: nothing */
{
    if (*y0 < sk_y0) *y0 = sk_y0;
    if (*y1 >= sk_y1) *y1 = sk_y1 - 1;
    return *y0 <= *y1;
}
/* an anti-aliased box [x0, x1) x [y0, y1) */
__attribute__((minsize)) static void lg_box(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t py0 = y0 >> 4, py1 = (y1 - 1) >> 4, px0 = x0 >> 4, px1 = (x1 - 1) >> 4, x, y;
    if (!lg_rows(&py0, &py1)) return;
    for (y = py0; y <= py1; y++) {
        int32_t cy = lg_ov(y * 16, y * 16 + 16, y0, y1);
        for (x = px0; x <= px1; x++) sk_blend(x, y, c, (cy * lg_ov(x * 16, x * 16 + 16, x0, x1)) >> 4);
    }
}
/* a rounded box, corner radius r >= 16 (1 px) */
__attribute__((minsize)) static void lg_rbox(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t py0 = y0 >> 4, py1 = (y1 - 1) >> 4, px0 = x0 >> 4, px1 = (x1 - 1) >> 4, x, y;
    int32_t ix0 = x0 + r, ix1 = x1 - r, iy0 = y0 + r, iy1 = y1 - r;
    if (!lg_rows(&py0, &py1)) return;
    for (y = py0; y <= py1; y++) {
        int32_t cy = y * 16 + 8, dy = cy < iy0 ? iy0 - cy : cy > iy1 ? cy - iy1 : 0;
        for (x = px0; x <= px1; x++) {
            int32_t cx = x * 16 + 8, dx = cx < ix0 ? ix0 - cx : cx > ix1 ? cx - ix1 : 0, a;
            if (!dx && !dy) { sk_blend(x, y, c, 16); continue; }
            a = r + 8 - (int32_t)(dx && dy ? lg_isqrt((uint32_t)(dx * dx + dy * dy)) : (uint32_t)(dx + dy));
            sk_blend(x, y, c, a > 16 ? 16 : a);
        }
    }
}
__attribute__((minsize)) static void lg_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t py0 = (cy - r) >> 4, py1 = (cy + r) >> 4, px0 = (cx - r) >> 4, px1 = (cx + r) >> 4, x, y;
    int32_t ri = r - 8, ro = r + 8;
    if (!lg_rows(&py0, &py1)) return;
    for (y = py0; y <= py1; y++) {
        int32_t dy = y * 16 + 8 - cy;
        for (x = px0; x <= px1; x++) {
            int32_t dx = x * 16 + 8 - cx, d2 = dx * dx + dy * dy, a;
            if (ri > 0 && d2 <= ri * ri) a = 16;
            else if (d2 >= ro * ro) continue;
            else a = ro - (int32_t)lg_isqrt((uint32_t)d2);
            sk_blend(x, y, c, a > 16 ? 16 : a);
        }
    }
}
__attribute__((minsize)) static void lg_ring(int32_t cx, int32_t cy, int32_t r, int32_t w, uint16_t c, uint16_t fill)   /* outline w, filled */
{
    lg_disc(cx, cy, r, c); lg_disc(cx, cy, r - w, fill);
}
/* an anti-aliased line of width w with flat ends (as PIL draws them) */
__attribute__((minsize)) static void lg_line(int32_t xa, int32_t ya, int32_t xb, int32_t yb, int32_t w, uint16_t c)
{
    int32_t vx = xb - xa, vy = yb - ya, L = (int32_t)lg_isqrt((uint32_t)(vx * vx + vy * vy)), h = w / 2, x, y;
    int32_t px0 = ((xa < xb ? xa : xb) - h - 16) >> 4, px1 = ((xa > xb ? xa : xb) + h + 16) >> 4;
    int32_t py0 = ((ya < yb ? ya : yb) - h - 16) >> 4, py1 = ((ya > yb ? ya : yb) + h + 16) >> 4;
    if (L == 0 || !lg_rows(&py0, &py1)) return;
    for (y = py0; y <= py1; y++)
        for (x = px0; x <= px1; x++) {
            int32_t px = x * 16 + 8 - xa, py = y * 16 + 8 - ya;
            int32_t s = (px * vx + py * vy) / L, d = (px * vy - py * vx) / L, cp, ca;
            if (d < 0) d = -d;
            cp = lg_ov(d - 8, d + 8, -h, h); ca = lg_ov(s - 8, s + 8, 0, L);
            if (cp && ca) sk_blend(x, y, c, (cp * ca) >> 4);
        }
}
/* a regular hexagon, a vertex up and down (the toggle's nut); ap = the apothem */
__attribute__((minsize)) static void lg_hex(int32_t cx, int32_t cy, int32_t ap, uint16_t c)
{
    int32_t R = ap * 1183 / 1024 + 16, py0 = (cy - R) >> 4, py1 = (cy + R) >> 4, x, y;
    if (!lg_rows(&py0, &py1)) return;
    for (y = py0; y <= py1; y++)
        for (x = (cx - R) >> 4; x <= (cx + R) >> 4; x++) {
            int32_t ax = x * 16 + 8 - cx, ay = y * 16 + 8 - cy, d, d2, a;
            if (ax < 0) ax = -ax;
            if (ay < 0) ay = -ay;
            d = ax - ap; d2 = (ax * 512 + ay * 887) / 1024 - ap;
            if (d2 > d) d = d2;
            a = 8 - d;
            if (a > 0) sk_blend(x, y, c, a > 16 ? 16 : a);
        }
}
__attribute__((minsize)) static void lg_polar(int32_t cx, int32_t cy, int32_t r, int32_t a, int32_t *x, int32_t *y)   /* a: 256 a turn, 0 up */
{
    *x = cx + ((r * sk_sin(a)) >> 14);
    *y = cy - ((r * sk_cos(a)) >> 14);
}
__attribute__((minsize)) static int32_t lg_deg(int32_t d10) { return d10 >= 0 ? (d10 * 256 + 1800) / 3600 : -((-d10 * 256 + 1800) / 3600); }   /* 1/10 degrees -> 256 */

/* ------------------------------------------------------------------ text (2-bit glyphs) */
__attribute__((minsize)) static int32_t lg_gi(const lg_font_t *f, uint8_t ch)
{
    uint32_t g;
    if (ch < 32u) return -1;
    g = ch - 32u < f->nmap ? f->map[ch - 32u] : 255u;
    if (g == 255u && ch >= 'a' && ch <= 'z') g = f->map[ch - 64u];
    return g == 255u ? -1 : (int32_t)g;
}
__attribute__((minsize)) static int32_t lg_tw(const lg_font_t *f, const char *s)    /* width in px; -1: a character the font does not have */
{
    int32_t w4 = 0, g;
    for (; *s; s++) { if ((g = lg_gi(f, (uint8_t)*s)) < 0) return -1; w4 += f->g[g].adv4; }
    return (w4 + 2) >> 2;
}
__attribute__((minsize)) static void lg_text(int32_t x, int32_t ycap, const lg_font_t *f, const char *s, uint16_t c)   /* x: the pen, ycap: cap top */
{
    static const uint8_t A[4] = {0, 5, 11, 16};
    int32_t x4 = x * 4, y0 = ycap - f->top, g;
    if (!SK_IN(y0, y0 + f->h)) return;
    for (; *s; s++) {
        const lg_glyph_t *gl;
        int32_t gx, gy, bpr;
        if ((g = lg_gi(f, (uint8_t)*s)) < 0) continue;
        {
            const uint8_t *d = f->data;                     /* (the glyph's bytes follow the earlier glyphs') */
            int32_t k;
            for (k = 0; k < g; k++) d += (f->g[k].gh * f->g[k].bw + 3) / 4;   /* v2.2.11: one 2-bit stream a glyph */
            gl = &f->g[g]; bpr = gl->bw;
            for (gy = 0; gy < gl->gh; gy++) {
            int32_t yy = y0 + gl->ty + gy, px = ((x4 + 2) >> 2) + gl->lx;
            uint32_t i0 = (uint32_t)(gy * bpr);
            if (yy < sk_y0 || yy >= sk_y1) continue;
            for (gx = 0; gx < gl->bw; gx++) {
                uint32_t i = i0 + (uint32_t)gx, a = (d[i >> 2] >> (6 - 2 * (i & 3u))) & 3u;
                if (a) sk_blend(px + gx, yy, c, A[a]);
            }
            }
        }
        x4 += gl->adv4;
    }
}
__attribute__((minsize)) static void lg_textc(int32_t cx16, int32_t ycap, const lg_font_t *f, const char *s, uint16_t c)   /* centred on cx (1/16 px) */
{
    int32_t w = lg_tw(f, s);
    lg_text((cx16 - w * 8 + 8) >> 4, ycap, f, s, c);
}
__attribute__((minsize)) static void lg_bm(int32_t x, int32_t ycap, const lg_bm_t *b, uint16_t c)   /* x: the pen */
{
    static const uint8_t A[4] = {0, 5, 11, 16};
    int32_t gx, gy, y0 = ycap + b->ty, bpr = (b->w + 3) / 4;
    if (!SK_IN(y0, y0 + b->h)) return;
    for (gy = 0; gy < b->h; gy++) {
        if (y0 + gy < sk_y0 || y0 + gy >= sk_y1) continue;
        for (gx = 0; gx < b->w; gx++) {
            uint32_t a = (b->d[gy * bpr + (gx >> 2)] >> (6 - 2 * (gx & 3))) & 3u;
            if (a) sk_blend(x + b->lx + gx, y0 + gy, c, A[a]);
        }
    }
}
/* the mockups' fit(): Liberation Sans Bold at size, then Barlow Condensed Bold shrinking, down to the last font */
static const lg_font_t *const LG_FIT_LABEL[] = {&LGF_LB15, &LGF_LB14, &LGF_BC16, &LGF_BC14};
static const lg_font_t *const LG_FIT_VAL[] = {&LGF_LB28, &LGF_BC28, &LGF_BC26, &LGF_BC22, &LGF_BC17, &LGF_BC16};
static const lg_font_t *const LG_FIT_V22[] = {&LGF_LB22, &LGF_BC22, &LGF_BC17};
static const lg_font_t *const LG_FIT_V16[] = {&LGF_LB16, &LGF_LB15, &LGF_BC17, &LGF_BC16, &LGF_BC14};
static const lg_font_t *const LG_FIT_DF[] = {&LGF_GD14, &LGF_GD13};
__attribute__((minsize)) static const lg_font_t *lg_fit(const lg_font_t *const *ch, uint32_t n, const char *s, int32_t maxw, int *ok)
{
    uint32_t i;
    for (i = 0; i < n; i++) { int32_t w = lg_tw(ch[i], s); if (w >= 0 && w <= maxw) { if (ok) *ok = 1; return ch[i]; } }
    if (ok) *ok = 0;
    return ch[n - 1];
}
#define LG_N(a) (sizeof (a) / sizeof (a)[0])
__attribute__((minsize)) static int32_t lg_fit_text(const lg_font_t *const *ch, uint32_t n, int32_t cx16, int32_t ycap, const char *s, int32_t maxw, uint16_t c)
{
    int ok;
    const lg_font_t *f = lg_fit(ch, n, s, maxw, &ok);
    lg_textc(cx16, ycap, f, s, c);
    return ok;
}
/* a label: one line, or split at a space / after a "/" (the narrower longest half) onto two lines; returns lines */
__attribute__((minsize)) static int lg_split(const char *s, int32_t maxw, char *a, char *b)
{
    int32_t i, best = -1, bw = 0x7FFF, ws = lg_tw(&LGF_LB14, s), wb = lg_tw(&LGF_BC16, s);
    if ((ws >= 0 && ws <= maxw) || (wb >= 0 && wb <= maxw)) return 1;
    for (i = 0; s[i]; i++) {
        int32_t m, w1, w2, k = s[i] == '/' ? i + 1 : i;
        if (s[i] != ' ' && s[i] != '/') continue;
        sk_cpy(a, s, (uint32_t)k + 1u); sk_cpy(b, s + i + 1, 16);
        w1 = lg_tw(&LGF_LB15, a); w2 = lg_tw(&LGF_LB15, b); m = w1 > w2 ? w1 : w2;
        if (m < bw) { bw = m; best = i; }
    }
    if (best < 0) return 1;
    sk_cpy(a, s, (uint32_t)(s[best] == '/' ? best + 1 : best) + 1u); sk_cpy(b, s + best + 1, 16);
    return 2;
}

/* ------------------------------------------------------------------ view state */
enum { LGK_NONE, LGK_RO, LGK_KNOB, LGK_SEL, LGK_BTN, LGK_DFKNOB, LGK_TOG, LGK_SLD, LGK_SWT, LGK_PWR };   /* (the last four: the SH-101 pages) */
enum { LGL_NONE, LGL_RED_OFF, LGL_RED_ON, LGL_MEG_OFF, LGL_MEG_ON };
typedef struct {
    uint8_t kind, n, pos, led, fr, ed;      /* fr: slider position 0..255; ed: just edited */
    int16_t ang;                          /* knobs: 256 a turn, 0 up */
    char lab[16], val[16], bar[8];
} lg_cell_t;
typedef struct { char title[30]; uint8_t bassline, sh; } lg_hdr_t;   /* sh: 1..9 on an SH-101 page */                         /* band 0 */
typedef struct { uint8_t dflook, w[4]; lg_cell_t c[4]; } lg_cells_t;                    /* bands 0..3 */
typedef struct { char model[12], msg[30], popn[16], pop[16], hint[26]; uint16_t bpm; uint8_t ext, df, gate; int8_t trn;   /* v2.2: trn = the KEY plate (UX4) */
                 uint8_t live, radio, vfr; tbr_vis_t v; } lg_band_t;   /* bands 3..4; v2.2 LIVE chips (bit 7 LIVE, 0 303, 1 DRUMS, 2 GHOST, 3 THROW, 4 FROZEN),
                                                                         RADIO (v: the tbrv snapshot, seq 0; vfr: the core-1 frame shown, TBR_VIS_C1) */
typedef struct { uint8_t x0x, play, cur, steps[16]; uint16_t keyled; } lg_low_t;      /* bands 4..5 */
static lg_hdr_t lg_h SK_BSS, lg_h_shown SK_BSS;
static lg_cells_t lg_c SK_BSS, lg_c_shown SK_BSS;
static lg_band_t lg_b SK_BSS, lg_b_shown SK_BSS;
static lg_low_t lg_l SK_BSS, lg_l_shown SK_BSS;
static uint8_t lg_valid SK_BSS;
static uint32_t lg_pending SK_BSS;

/* ------------------------------------------------------------------ panel parts */
#define P16(v) ((int32_t)(v) * 16)
__attribute__((minsize)) static void lg_silver(int32_t cx, int32_t cy, int32_t r, int32_t a, int scale)   /* cx, cy, r: 1/16 px */
{
    int32_t i, kr = r * 86 / 100, cr = kr * 72 / 100, x0, y0, x1, y1, pw = r / 9 > 32 ? r / 9 : 32;
    if (!SK_IN((cy - r - 160) >> 4, (cy + r + 160) >> 4)) return;
    if (scale)                                                      /* 10 dashes and the square at 12 o'clock */
        for (i = 0; i < 11; i++) {
            int32_t t = lg_deg(-1350 + 270 * i);
            if (i == 5) { lg_polar(cx, cy, r + 96, t, &x0, &y0); lg_box(x0 - 26, y0 - 26, x0 + 26, y0 + 26, LG_INK); continue; }
            lg_polar(cx, cy, r + 64, t, &x0, &y0); lg_polar(cx, cy, r + 128, t, &x1, &y1);
            lg_line(x0, y0, x1, y1, 21, LG_INK);
        }
    lg_disc(cx, cy, r + 24, LG_COLLAR);
    lg_disc(cx, cy, r - 8, LG_WELL);
    lg_disc(cx, cy + 16, kr, LG_KNURL_D);
    lg_disc(cx, cy, kr, LG_KNURL);
    for (i = 0; i < 28; i++) {                                      /* knurl ridges */
        int32_t t = (i * 256 + 14) / 28;
        lg_polar(cx, cy, kr * 74 / 100, t, &x0, &y0); lg_polar(cx, cy, kr, t, &x1, &y1);
        lg_line(x0, y0, x1, y1, 14, (i & 1) ? LG_KNURL_D : LG_KNURL_L);
    }
    lg_disc(cx, cy, cr, LG_CAP);
    lg_disc(cx - cr * 18 / 100, cy - cr * 18 / 100, cr * 70 / 100, LG_CAP_M);
    lg_disc(cx - cr * 30 / 100, cy - cr * 30 / 100, cr * 35 / 100, LG_CAP_HI);
    lg_polar(cx, cy, cr * 15 / 100, a, &x0, &y0); lg_polar(cx, cy, kr * 98 / 100, a, &x1, &y1);
    lg_line(x0, y0, x1, y1, pw, LG_INK);
}
__attribute__((minsize)) static void lg_selector(int32_t cx, int32_t cy, int32_t r, int32_t n, int32_t pos)   /* MODE-style: knob + dots */
{
    int32_t span = n == 2 ? 1200 : 1500, i, x, y;
    if (n < 2) n = 2;
    for (i = 0; i < n; i++) {
        lg_polar(cx, cy, r + 112, lg_deg(-span / 2 + span * i / (n - 1)), &x, &y);
        lg_disc(x, y, i == pos ? 35 : 24, LG_INK);
    }
    lg_silver(cx, cy, r, lg_deg(-span / 2 + span * pos / (n - 1)), 0);
}
__attribute__((minsize)) static void lg_button(int32_t cx, int32_t cy, int32_t w, int32_t h, int led)   /* the 303's tan button (1/16 px) */
{
    if (led) lg_disc(cx, cy - h / 2 - 96, 45, led == 2 ? LG_LED_ON : LG_LED_OFF);
    lg_box(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, LG_BTN_LO);
    lg_box(cx - w / 2, cy - h / 2, cx + w / 2 - 16, cy + h / 2 - 24, LG_BTN_HI);
    lg_box(cx - w / 2 + 24, cy - h / 2 + 24, cx + w / 2 - 32, cy + h / 2 - 48, LG_BTN);
}
__attribute__((minsize)) static void lg_dfknob(int32_t cx, int32_t cy, int32_t r, int32_t a)   /* Devil Fish pot: 0 2 4 6 8 scale */
{
    int32_t i, x0, y0, x1, y1;
    if (!SK_IN((cy - r - 240) >> 4, (cy + r + 200) >> 4)) return;
    for (i = 0; i < 9; i++) {
        int32_t t = -96 + 24 * i;
        lg_polar(cx, cy, r + 48, t, &x0, &y0); lg_polar(cx, cy, r + 96, t, &x1, &y1);
        lg_line(x0, y0, x1, y1, 18, LG_INK);
    }
    for (i = 0; i < 5; i++) {
        char d[2] = {(char)('0' + 2 * i), 0};
        lg_polar(cx, cy, r + 160, -96 + 48 * i, &x0, &y0);
        lg_textc(x0, (y0 - 56 + 8) >> 4, &LGF_LB9D, d, LG_INK);
    }
    lg_disc(cx + 16, cy + 32, r, LG_DFSHADOW);
    lg_disc(cx, cy, r, LG_DFKNOB);
    for (i = 0; i < 24; i++) {
        int32_t t = (i * 256 + 12) / 24;
        lg_polar(cx, cy, r * 80 / 100, t, &x0, &y0); lg_polar(cx, cy, r, t, &x1, &y1);
        lg_line(x0, y0, x1, y1, 14, LG_DFKNOB_H);
    }
    lg_disc(cx, cy, r * 78 / 100, LG_DFKNOB_C);
    lg_polar(cx, cy, r / 10, a, &x0, &y0); lg_polar(cx, cy, r * 95 / 100, a, &x1, &y1);
    lg_line(x0, y0, x1, y1, 32, LG_DFPTR);
}
__attribute__((minsize)) static void lg_toggle(int32_t cx, int32_t cy, int32_t pos, int32_t n)   /* chrome bat toggle: 2 up, 1 centre, 0 down */
{
    int32_t i, dy = pos == 2 ? -1 : pos == 1 ? 0 : 1;
    if (!SK_IN((cy - 260) >> 4, (cy + 260) >> 4)) return;
    for (i = 0; i < 3; i++) {
        if (n == 2 && i == 1) continue;
        if (i == pos) lg_disc(cx - 304, cy + 192 - 192 * i, 35, LG_INK);
        else lg_ring(cx - 304, cy + 192 - 192 * i, 35, 16, LG_INK, LG_DFPLATE);
    }
    lg_line(cx - 304, cy - 192, cx - 304, cy + 192, 13, LG_INK);
    lg_hex(cx, cy, 125, LG_CHROME_D);
    lg_hex(cx, cy, 121, LG_CHROME);
    lg_ring(cx, cy, 88, 13, LG_CHROME_D, LG_NUT_IN);
    if (dy) {
        lg_line(cx, cy, cx, cy + dy * 240, 72, LG_CHROME_D); lg_line(cx, cy, cx, cy + dy * 240, 48, LG_CHROME);
        lg_ring(cx, cy + dy * 240, 48, 13, LG_CHROME_D, LG_CHROME);
    } else lg_ring(cx, cy, 56, 13, LG_CHROME_D, LG_CHROME);
}
__attribute__((minsize)) static void lg_plate(int32_t x0, int32_t y0, int32_t x1, int32_t y1)   /* the Devil Fish plate (px) */
{
    lg_rbox(P16(x0), P16(y0), P16(x1), P16(y1), 80, LG_DFEDGE);
    lg_rbox(P16(x0) + 16, P16(y0) + 16, P16(x1) - 16, P16(y1) - 16, 64, LG_DFPLATE);
}

/* ------------------------------------------------------------------ painting */
__attribute__((minsize)) static void lg_paint_hdr(const lg_hdr_t *h)
{
    int32_t w;
    if (!SK_IN(0, 23)) return;
    w = lg_tw(&LGF_LB14, h->title);
    lg_box(P16(3), P16(3), P16(3 + w + 10), P16(19), LG_BLK);
    lg_text(8, 6, &LGF_LB14, h->title, LG_WHITE);
    if (h->bassline && 3 + w + 10 + 6 <= 236 - LGW_BASSLINE.adv) lg_bm(236 - LGW_BASSLINE.adv, 4, &LGW_BASSLINE, LG_INK);
    sk_fill(0, 22, 240, 1, LG_SEAM);
}
__attribute__((minsize)) static const char *lg_vsplit(const char *v)      /* a two-line value: at the space that halves it best */
{
    const char *sp = 0;
    int32_t i, n = (int32_t)s_len(v), bd = 0x7FFF;
    for (i = 0; v[i]; i++) if (v[i] == ' ') { int32_t d = i > n - i - 1 ? i : n - i - 1; if (d < bd) { bd = d; sp = &v[i]; } }   /* (a tie: the longer half below, where smaller fonts are) */
    return sp;
}
__attribute__((minsize)) static void lg_value(const lg_cell_t *c, int32_t cx16, int32_t cw, int df)
{
    char a[16], *sp = 0;
    int32_t mw = df ? cw - 4 : cw - 2;
    int ok;
    if (!c->val[0]) return;
    lg_fit(LG_FIT_VAL, 4, c->val, mw, &ok);                            /* (down to Barlow 22, else two lines) */
    sp = (char *)lg_vsplit(c->val);
    if (ok || !sp) { lg_fit_text(LG_FIT_VAL, LG_N(LG_FIT_VAL), cx16, 103, c->val, mw, LG_INK); return; }
    sk_cpy(a, c->val, (uint32_t)(sp - c->val) + 1u);                   /* two lines ("ON" / "NORMAL") */
    lg_fit_text(LG_FIT_V22, LG_N(LG_FIT_V22), cx16, df ? 96 : 100, a, mw, LG_INK);
    lg_fit_text(LG_FIT_V16, LG_N(LG_FIT_V16), cx16, df ? 113 : 119, sp + 1, mw, LG_INK);
}
__attribute__((minsize)) static void lg_paint_cells(const lg_cells_t *v)
{
    int32_t i, x = 0;
    if (!SK_IN(23, 127)) return;
    if (v->dflook) lg_plate(2, 25, 238, 126);
    for (i = 0; i < 4; i++) {
        const lg_cell_t *c = &v->c[i];
        int32_t cw = v->w[i], cx = P16(x) + P16(cw) / 2, ky = 72, lines = 1;
        char a[16], b[16];
        x += cw;
        if (c->kind == LGK_NONE) continue;
        if (v->dflook) {                                            /* mixed-case plate labels, stacked */
            int32_t j, sp = -1, sl = -1;
            ky = 80;
            for (j = 0; c->lab[j]; j++) { if (c->lab[j] == ' ' && sp < 0) sp = j; if (c->lab[j] == '/' && sl < 0) sl = j; }
            if (lg_tw(&LGF_GD14, c->lab) <= cw - 2 || (sp < 0 && sl < 0))
                lg_fit_text(LG_FIT_DF, LG_N(LG_FIT_DF), cx, 33, c->lab, cw - 2, LG_INK);
            else {                                                  /* at the first space ("Acc" / "Sw/Hi Res"), or after "/" */
                int32_t k = (sl >= 0 && (sp < 0 || sp > sl)) ? sl + 1 : sp, skip = k == sp ? 1 : 0;
                sk_cpy(a, c->lab, (uint32_t)k + 1u); sk_cpy(b, c->lab + k + skip, 16);
                lg_fit_text(LG_FIT_DF, LG_N(LG_FIT_DF), cx, 27, a, cw - 2, LG_INK); lg_fit_text(LG_FIT_DF, LG_N(LG_FIT_DF), cx, 41, b, cw - 2, LG_INK);
            }
        } else {
            lines = lg_split(c->lab, cw - 2, a, b);
            if (lines == 2) {
                lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), cx, 26, a, cw - 2, LG_INK);
                lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), cx, 39, b, cw - 2, LG_INK);
                ky = 76;
            } else lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), cx, 28, c->lab, cw - 6, LG_INK);
        }
        switch (c->kind) {
        case LGK_KNOB: lg_silver(cx, P16(ky), P16(19), c->ang, 1); break;
        case LGK_SEL: lg_selector(cx, P16(ky), P16(17), c->n, c->pos); break;
        case LGK_DFKNOB: lg_dfknob(cx, P16(ky), P16(12), c->ang); break;
        case LGK_TOG: lg_toggle(cx + P16(5), P16(ky), c->pos, c->n); break;
        case LGK_BTN:
            lg_box(cx - P16(24), P16(ky - 22), cx + P16(24), P16(ky - 10), LG_BLK);
            lg_textc(cx, ky - 19, &LGF_LB11, c->bar, LG_WHITE);
            lg_button(cx, P16(ky + 12), P16(16), P16(20), c->led);
            break;
        }
        if (c->kind != LGK_BTN && c->led) {
            if (v->dflook) lg_disc(cx + P16(22), P16(ky - 20), c->led >= LGL_MEG_OFF ? 42 : 45,
                                   c->led == LGL_MEG_ON ? LG_MEG_ON : c->led == LGL_MEG_OFF ? LG_MEG_OFF : c->led == LGL_RED_ON ? LG_LED_ON : LG_LED_OFF);
            else lg_disc(cx + P16(23), P16(ky + 19), 45, c->led == LGL_RED_ON ? LG_LED_ON : LG_LED_OFF);
        }
        lg_value(c, cx, cw, v->dflook);
    }
}
/* v2.2 RADIO, variant A (a placeholder until the animation spec): the right of the band is an INTENSITY meter (16 segments, the 303's LED
 * colours); SKIP: "SKIP" and three chevrons stepping right with the 16ths until the next track starts. The knobs above are the 303's four
 * (RADIO turns them; they move as it plays) and the row below is the 303 pattern with the step playing. Painted by the screen loop only. */
/* v2.2 hook for a visualizer that renders on core 1 (the design is pending; nothing of this is built unless TBR_VIS_C1 is defined).
 * The area is TBR_VIS_X/Y/W/H in screen pixels (the right of the lettering band and the band below it, where the placeholder draws).
 * Two frames: core 0 shows tbr_vis_fb[tbr_vis_front]; core 1 draws into the other one only while tbr_vis_want is 1, then flips
 * tbr_vis_front and clears tbr_vis_want. Core 0 sets tbr_vis_want again once a whole screen frame has been painted (lg_present), so the
 * two cores never touch the same frame. Pixels are stored as the LCD wants them (byte-swapped RGB565, as cv_px). Core 1's slice is
 * tbr_vis_c1(t0), called at the end of tbd_job with the half's start time: it must stop on its own budget (fm1_c1_ticks() - t0) well
 * inside the half, so the drums and the pad are never late (a late core 1 holds it for good: "1 CORE LATE"). Input: tbrv (the seqlock
 * snapshot in tb303_app.c). */
#ifdef TBR_VIS_C1
/* (the frames and the area: tb303_drums.c, before tbd_job) */
__attribute__((minsize)) static void lg_vis_blit(void)   /* core 0: the front frame into the strip being painted */
{
    int32_t y0 = TBR_VIS_Y, y1 = TBR_VIS_Y + TBR_VIS_H - 1, y;
    if (!lg_rows(&y0, &y1)) return;
    for (y = y0; y <= y1; y++)
        memcpy(&cv_px[(uint32_t)(y + cv_oy) * cv_w + TBR_VIS_X], &tbr_vis_fb[tbr_vis_front][(uint32_t)(y - TBR_VIS_Y) * TBR_VIS_W], TBR_VIS_W * 2u);
}
#endif
__attribute__((minsize)) static void lg_radio_band(const lg_band_t *b)
{
#ifdef TBR_VIS_C1
    if (b->vfr) { lg_vis_blit(); return; }          /* (until core 1's first frame: the placeholder) */
#endif
    int32_t k, n = ((int32_t)b->v.inten * 16 + 126) / 127;
    if (b->v.skip) {
        lg_text(118, 133, &LGF_BC14, "SKIP", LG_PATRED);
        for (k = 0; k < 3; k++) {
            int32_t x = 160 + k * 24 + (b->v.cnt & 3) * 4;
            lg_line(P16(x), P16(132), P16(x + 9), P16(140), 40, LG_PATRED);
            lg_line(P16(x + 9), P16(140), P16(x), P16(148), 40, LG_PATRED);
        }
    } else lg_text(118, 133, &LGF_BC14, "INTENSITY", LG_INK);
    for (k = 0; k < 16; k++) lg_box(P16(118 + k * 7), P16(155), P16(118 + k * 7 + 5), P16(168), k < n ? (k >= 12 ? LG_LED_PLAY : LG_LED_ON) : LG_LED_OFF);
}
__attribute__((minsize)) static void lg_paint_band(const lg_band_t *b)
{
    int32_t w;
    char n[8];
    if (!SK_IN(126, 172)) return;
    w = lg_tw(&LGF_LB14, b->model);
    lg_box(P16(4), P16(132), P16(4 + w + 10), P16(148), LG_BLK);
    lg_text(9, 135, &LGF_LB14, b->model, LG_WHITE);
    lg_text(4, 157, &LGF_LB14, b->ext ? "EXT" : "TEMPO", b->ext ? LG_LED_ON : LG_INK);   /* (following MIDI clock: a red EXT, the host's tempo) */
    w = 4 + lg_tw(&LGF_LB14, b->ext ? "EXT " : "TEMPO ");
    u2s(n, (int)b->bpm);
    lg_text(w, 153, &LGF_LB18D, n, LG_INK);
    if (b->radio) lg_radio_band(b);
    else if (b->live) {                                             /* v2.2 LIVE: what plays (lit) and what is muted (dark) */
        static const char *const NM[4] = {"303", "DRUMS", "GHOST", "THROW"};
        int32_t k;
        for (k = 0; k < 4; k++) {
            int32_t x = 116 + (k & 1) * 62, y = 129 + (k >> 1) * 22, on = (b->live >> k) & 1;
            const char *s = k == 2 && (b->live & 0x10u) ? "FROZEN" : NM[k];
            lg_box(P16(x), P16(y), P16(x + 58), P16(y + 19), on ? LG_PATRED : LG_INK);
            if (!on) lg_box(P16(x + 1), P16(y + 1), P16(x + 57), P16(y + 18), LG_PANEL);
            lg_textc(P16(x + 29), y + 3, &LGF_BC14, s, on ? LG_WHITE : LG_INK);
        }
    } else if (b->df) {
        int32_t x = 232 - LGW_DEVIL.adv;
        lg_plate(112, 126, 238, 170);
        lg_bm(x, 133, &LGW_DEVIL, LG_DFRED);
        lg_disc(P16(x) + LG_GATE_DX16, LG_GATE_CY16, LG_GATE_R16, b->gate ? LG_GATE_ON : LG_MEG_OFF);   /* Gate LED in the "e" */
        if (!b->trn) {                                              /* (transposed: the KEY plate takes this line) */
            if (b->hint[0]) lg_textc(P16(175), 157, &LGF_BC14, b->hint, LG_INK);   /* v2.2.5: the hint line, centred in the plate */
            else lg_bm(232 - LGW_DFBL.adv, 157, &LGW_DFBL, LG_INK);
        }
    } else {
        lg_bm(236 - LGW_HV303.adv, 132, &LGW_HV303, LG_INK);
        sk_fill(124, 154, 112, 1, LG_INK);
        if (b->hint[0]) lg_text(236 - lg_tw(&LGF_BC14, b->hint), 157, &LGF_BC14, b->hint, LG_INK);   /* v2.2.5: the hint line where "Computer Controlled" was */
        else lg_bm(236 - LGW_CC.adv, 158, &LGW_CC, LG_INK);
    }
    if (b->trn) {                                                   /* v2.2 (UX4): the key is not the pattern's own: always shown */
        char t[12];
        int32_t tw, x = 4 + lg_tw(&LGF_LB14, b->model) + 14, y = 132;
        s_cpy(t, b->trn > 0 ? "KEY +" : "KEY "); u2s(t + s_len(t), b->trn);
        tw = lg_tw(&LGF_LB14, t);
        if (b->df) { x = 228 - tw; y = 153; }                       /* (DEVILFISH: inside the plate, under "Devil Fish") */
        lg_box(P16(x), P16(y), P16(x + tw + 8), P16(y + 16), LG_PATRED);
        lg_text(x + 4, y + 3, &LGF_LB14, t, LG_WHITE);
    }
    if (b->msg[0] || b->pop[0]) {                                   /* a message / a control not on this page */
        lg_box(P16(4), P16(129), P16(236), P16(170), LG_PATRED);
        lg_box(P16(5), P16(130), P16(235), P16(169), LG_BLK);
        if (b->msg[0]) lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), P16(120), 144, b->msg, 224, LG_WHITE);
        else {
            lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), P16(120), 133, b->popn, 224, LG_POPNAME);
            lg_fit_text(LG_FIT_VAL, LG_N(LG_FIT_VAL), P16(120), 148, b->pop, 224, LG_WHITE);
        }
    }
}
static const uint8_t LG_WSEMI[8] = {0, 2, 4, 5, 7, 9, 11, 12};
static const uint8_t LG_BSEMI[5] = {1, 3, 6, 8, 10}, LG_BPOS[5] = {1, 2, 4, 5, 6};
__attribute__((minsize)) static void lg_paint_low(const lg_low_t *l)
{
    int32_t i;
    if (!SK_IN(171, 240)) return;
    sk_fill(0, 172, 240, 68, LG_PANEL_L);
    sk_fill(0, 171, 240, 1, LG_SEAM_L);
    if (!l->x0x) {                                                  /* one octave of the 303's keys */
        sk_fill(4, 176, 232, 50, LG_INK); sk_fill(5, 177, 230, 48, LG_KEYBG);
        for (i = 1; i < 8; i++) lg_line(P16(4 + i * 29), P16(198), P16(4 + i * 29), P16(226), 13, LG_INK);
        for (i = 0; i < 5; i++) {
            int32_t bx = 4 + LG_BPOS[i] * 29;
            sk_fill(bx - 9, 176, 18, 28, LG_BLK);
            lg_button(P16(bx), P16(193), P16(10), P16(14), (l->keyled >> LG_BSEMI[i]) & 1u ? 2 : 1);
        }
        for (i = 0; i < 8; i++) lg_button(P16(4 + i * 29) + 232, P16(214), P16(11), P16(15), (l->keyled >> LG_WSEMI[i]) & 1u ? 2 : 1);
        lg_box(P16(4), P16(225), P16(236), P16(239), LG_BLK);
        for (i = 0; i < 8; i++) { char d[2] = {(char)('1' + i), 0}; lg_textc(P16(4 + i * 29) + 232, 229, &LGF_LB13D, d, LG_PATRED); }
    } else {                                                        /* drum pages: the 16 steps, x0x style */
        sk_fill(4, 176, 232, 48, LG_INK); sk_fill(5, 177, 230, 46, LG_KEYBG);
        for (i = 0; i < 16; i++) {
            int32_t cx = P16(4) + i * 232 + 116, s = l->steps[i];
            if (i && !(i & 3)) lg_line(P16(4) + i * 232, P16(176), P16(4) + i * 232, P16(224), 16, LG_INK);
            if (l->x0x == 2 && (s & 8) && i < 15) lg_line(cx, P16(186), cx + 232, P16(186), 30, LG_LED_ON);   /* v2.2 (UX1): a slide runs into the next step */
            if (l->x0x == 2 && (s & 0x80)) { lg_disc(cx, P16(186), 36, LG_INK); goto cur; }                  /* past the pattern's length */
            lg_disc(cx, P16(186), 45, (uint32_t)i == l->play ? LG_LED_PLAY : (s & 3) == 2 ? LG_LED_GH : (s & 3) ? LG_LED_ON : LG_LED_OFF);
            if (l->x0x == 2 && (s & 4) && (s & 3) == 1) lg_disc(cx, P16(186), 20, LG_WHITE);                  /* accent: a white core */
        cur:
            lg_button(cx, P16(206), P16(10), P16(18), 0);
            if ((uint32_t)i == l->cur) {
                lg_box(cx - 112, P16(194), cx + 112, P16(194) + 24, LG_INK); lg_box(cx - 112, P16(219) - 24, cx + 112, P16(219), LG_INK);
                lg_box(cx - 112, P16(194), cx - 88, P16(219), LG_INK); lg_box(cx + 88, P16(194), cx + 112, P16(219), LG_INK);
            }
        }
        lg_box(P16(4), P16(223), P16(236), P16(239), LG_BLK);
        for (i = 0; i < 16; i += 4) { char d[3]; u2s(d, i + 1); lg_textc(P16(4) + i * 232 + 116, 228, &LGF_LB13D, d, LG_PATRED); }
    }
}
#include "tb303_slider.c"
__attribute__((minsize)) static void lg_paint_bands(uint32_t mask)
{
    uint32_t b;
    for (b = 0; b < 6u; b++) {
        if (!(mask & (1u << b))) continue;
        sk_y0 = (int32_t)b * 40; sk_y1 = sk_y0 + 40;
        cv_begin(240, 40, LG_PANEL);
        cv_oy = -sk_y0;
        if (lg_h.sh) { sl_paint_face(&lg_h, &lg_c); sl_paint_band(&lg_b);
            sl_paint_keys(&lg_l);
        }
        else {
        lg_paint_hdr(&lg_h);
        lg_paint_cells(&lg_c);
        lg_paint_band(&lg_b);
        lg_paint_low(&lg_l); }
        cv_oy = 0;
        cv_blit(0, (uint32_t)sk_y0);
    }
}
__attribute__((minsize)) static void lg_present(void)
{
    uint32_t b, n = 0;
    if (!lg_valid || memcmp(&lg_h, &lg_h_shown, sizeof lg_h)) lg_pending |= 0x01u;
    if (lg_h.sh != lg_h_shown.sh) lg_pending |= 0x3Fu;               /* (an SH-101 page and another differ in every band) */
    if (!lg_valid || memcmp(&lg_c, &lg_c_shown, sizeof lg_c)) lg_pending |= 0x0Fu;
    if (!lg_valid || memcmp(&lg_b, &lg_b_shown, sizeof lg_b)) lg_pending |= 0x18u;
    if (!lg_valid || memcmp(&lg_l, &lg_l_shown, sizeof lg_l)) lg_pending |= 0x30u;
    lg_h_shown = lg_h; lg_c_shown = lg_c; lg_b_shown = lg_b; lg_l_shown = lg_l; lg_valid = 1;
    for (b = 0; b < 6u && n < 2u; b++)
        if (lg_pending & (1u << b)) { lg_paint_bands(1u << b); lg_pending &= ~(1u << b); n++; }
#ifdef TBR_VIS_C1
    if (!lg_pending) tbr_vis_want = 1;               /* (the whole frame is on the screen: core 1 may draw the next) */
#endif
}

/* ------------------------------------------------------------------ the view from the app state (after sk_build) */
static const uint8_t LG_W_DF1[4] = {64, 56, 62, 58}, LG_W_DF2[4] = {58, 58, 64, 60}, LG_W_DF3[4] = {62, 70, 56, 52};
__attribute__((noinline, minsize)) static int lg_is_selector(uint8_t fmt)          /* switch-like settings: a MODE-style selector (DEVILFISH look: a toggle) */
{
    return fmt == FMT_WAVE || fmt == FMT_OFFON || fmt == FMT_MUF || fmt == FMT_SWEEP || fmt == FMT_ACCSW || fmt == FMT_MODEL ||
           fmt == FMT_SOCT || fmt == FMT_CLOCK || fmt == FMT_GATE || fmt == FMT_LST || fmt == FMT_MUTATE ||
           fmt == FMT_CHANGE || fmt == FMT_FILL || fmt == FMT_NOTES || fmt == FMT_AUTO;
}
__attribute__((minsize)) static void lg_title_case(char *d, const char *s, uint32_t n)   /* "ACC SW/HI RES" -> "Acc Sw/Hi Res" (the Devil Fish plate) */
{
    uint32_t i;
    int up = 1;
    if (s[0] == 'S' && s[1] == 'E' && s[2] == 'L' && !s[3]) { sk_cpy(d, s, n); return; }   /* (SEL: the button's name) */
    for (i = 0; s[i] && i + 1u < n; i++) {
        char c = s[i];
        d[i] = (char)(!up && c >= 'A' && c <= 'Z' ? c + 32 : c);
        up = c == ' ' || c == '/';
    }
    d[i] = 0;
}
__attribute__((noinline, minsize)) static void lg_build(void)
{
    const tb_pat_t *p = ui_pat();
    int df = kn[TBK_MODEL] != 0, dfl = df && ui_page >= PG_DF1 && ui_page <= PG_DF3, i;
    uint8_t pe = 0, playcode = 0;
    char b[48];
    const tb_param_t *pp;
    memset(&lg_h, 0, sizeof lg_h); memset(&lg_c, 0, sizeof lg_c); memset(&lg_b, 0, sizeof lg_b); memset(&lg_l, 0, sizeof lg_l);
    if (tbs.running && tbs.play_step < 16u) sk_step_code(p, tbs.play_step, &playcode, &pe);
    /* header: the page plate ("EDIT NOTES 4/16 P1": the cursor), "Bass Line" in ORIGINAL where it fits */
    tb_title(b, sk_ext());                      /* (v2.2.5: STEP EDIT's "EDIT NOTES 4/16" is made there too) */
    sk_cpy(lg_h.title, b, sizeof lg_h.title);
    lg_h.bassline = (uint8_t)!df;
    if (ui_sec == SEC_101) lg_h.sh = (uint8_t)(ui_page - PG_SH1 + 1);
    /* the four controls */
    lg_c.dflook = (uint8_t)dfl;
    for (i = 0; i < 4; i++) lg_c.w[i] = 60;
    if (ui_page == PG_DF3) memcpy(lg_c.w, LG_W_DF3, 4);
    if (dfl && ui_page == PG_DF1) memcpy(lg_c.w, LG_W_DF1, 4);
    if (dfl && ui_page == PG_DF2) memcpy(lg_c.w, LG_W_DF2, 4);
    if (ui_page == PG_STEP) {                   /* PITCH knob, TIME selector, ACC and SLIDE buttons */
        uint32_t s = ui_cursor;
        int k = pitch_ix_of(p, s);
        uint8_t q = k >= 0 ? p->pitch[k & 15] : 0, t = p->time[s];
        lg_cell_t *c = lg_c.c;
        c[0].kind = LGK_KNOB; sk_cpy(c[0].lab, BOARD_SMK37 ? "K5 PITCH" : "K1 PITCH", 16);   /* v2.2 (UX7): the knob's own name (SMK K5-K8) */
        c[0].ang = (int16_t)sk_angle(k >= 0 ? (int32_t)(TBP_OCT(q) * 13u + TBP_KEY(q) % 13u) : 0, 0, 38);
        if (k >= 0) { s_cpy(b, NOTE_NAME[TBP_KEY(q) % 13u]); s_cat(b, TBP_OCT(q) == 0 ? " DOWN" : TBP_OCT(q) == 2 ? " UP" : ""); sk_cpy(c[0].val, b, 16); }
        else sk_cpy(c[0].val, "-", 16);
        c[1].kind = LGK_SEL; c[1].n = 3; c[1].pos = (uint8_t)(t == TB_NOTE ? 0 : t == TB_TIE ? 1 : 2); sk_cpy(c[1].lab, BOARD_SMK37 ? "K6 TIME" : "K2 TIME", 16);
        sk_cpy(c[1].val, t == TB_NOTE ? "NOTE" : t == TB_TIE ? "TIE" : "REST", 16);
        c[2].kind = LGK_BTN; sk_cpy(c[2].lab, BOARD_SMK37 ? "K7 ACC" : "K3 ACC", 16); sk_cpy(c[2].bar, "ACCENT", 8);
        c[3].kind = LGK_BTN; sk_cpy(c[3].lab, BOARD_SMK37 ? "K8 SLIDE" : "K4 SLIDE", 16); sk_cpy(c[3].bar, "SLIDE", 8);
        c[2].led = (uint8_t)(k >= 0 && (q & TBP_ACC) ? LGL_RED_ON : LGL_RED_OFF);
        c[3].led = (uint8_t)(k >= 0 && (q & TBP_SLD) ? LGL_RED_ON : LGL_RED_OFF);
        sk_cpy(c[2].val, k < 0 ? "-" : (q & TBP_ACC) ? "ON" : "OFF", 16);
        sk_cpy(c[3].val, k < 0 ? "-" : (q & TBP_SLD) ? "ON" : "OFF", 16);
    } else if (tbrv.on && tbr_mix) {            /* v2.2.8 RADIO MIX (FX in RADIO): DRUMS, 303, PAD, 101 LEVEL (v2.2.12; was KICK DRIVE) */
        static const char *const NM[4] = {"DRUMS", "303", "PAD", "101 LEVEL"};
        for (i = 0; i < 4; i++) {
            lg_cell_t *c = &lg_c.c[i];
            c->kind = LGK_KNOB; sk_cpy(c->lab, NM[i], 16);
            c->ang = (int16_t)sk_angle(tbr_mixv[i], 0, 127);
            tbr_mixt(b, (uint32_t)i, tbr_mixv[i], 1); sk_cpy(c->val, b, 16);
        }
    } else
        for (i = 0; i < 4; i++) {
            lg_cell_t *c = &lg_c.c[i];
            int32_t v, n;
            pp = &PG_PARAM[ui_page][i];
            if (pp->id == TBX_NONE) {
                if (ui_page == PG_DF3) {                /* the SEL BASS button: BASS ON / OFF (SEL on this page) */
                    c->kind = LGK_BTN; sk_cpy(c->lab, "SEL", 16); sk_cpy(c->bar, "BASS", 8);
                    c->led = (uint8_t)(tb_bass_on ? LGL_RED_ON : LGL_RED_OFF); sk_cpy(c->val, tb_bass_on ? "ON" : "OFF", 16);
                }
                continue;
            }
            if (dfl) lg_title_case(c->lab, pp->name, 16); else sk_cpy(c->lab, pp->name, 16);
            param_text(pp, b);
            if (lg_h.sh) {                              /* (the readout well is 52 px: "ARP UP-DN" -> "UP-DN", "-2 OCT 25%" -> "-2 OCT 25") */
                char *w = b; uint32_t n2 = s_len(b);
                if (n2 > 4 && b[0] == 'A' && b[1] == 'R' && b[2] == 'P' && b[3] == ' ') w = b + 4;
                if (n2 > 3 && b[n2 - 1] == '%' && b[n2 - 4] == ' ') b[n2 - 1] = 0;
                sk_cpy(c->val, w, 16);
            } else sk_cpy(c->val, b, 16);
            if (pp->fmt == FMT_RO) { c->kind = LGK_RO; continue; }
            v = param_get(pp->id); n = pp->hi - pp->lo + 1;
            if (lg_h.sh) {                              /* SH-101 pages: the panel's own controls */
                uint32_t pid = pp->id - TBX_H0;
                c->n = (uint8_t)pid; c->pos = (uint8_t)v; c->ed = (uint8_t)(ui_pop_id == pp->id + 1u);
                if (0) {}
                else if (pid == 0) c->kind = LGK_PWR;
                else if ((n <= 4 && pp->fmt == FMT_HTXT) || pid == 7) c->kind = LGK_SWT;
                else { c->kind = LGK_SLD; c->fr = (uint8_t)((v - pp->lo) * 255 / (pp->hi - pp->lo)); }
                continue;
            }
            if (pp->id == TBX_TEMPO) { c->kind = LGK_KNOB; c->ang = (int16_t)sk_angle(v < 40 ? 40 : v > 300 ? 300 : v, 40, 300); }
            else if (lg_is_selector(pp->fmt) && n >= 2 && n <= 4) {
                c->n = (uint8_t)n; c->pos = (uint8_t)(v - pp->lo);
                c->kind = dfl ? LGK_TOG : LGK_SEL;
                if (dfl) {                              /* toggle: lever up = 2, centre 1, down 0 */
                    if (n == 2) c->pos = (uint8_t)(c->pos * 2u);
                    if (pp->fmt == FMT_SWEEP) c->pos = (uint8_t)(2u - c->pos);   /* (Sweep Speed: FAST up, as tb303_skin.c) */
                }
            } else { c->kind = dfl ? LGK_DFKNOB : LGK_KNOB; c->ang = (int16_t)sk_angle(v, pp->lo, pp->hi); }
            if (pp->id == TBK_BASS) c->led = (uint8_t)(tb_bass_on ? LGL_RED_ON : LGL_RED_OFF);
            if (dfl && ui_page == PG_DF2 && i < 2)      /* MEG LEDs: the step playing now, normal / accented */
                c->led = (uint8_t)(((playcode & 3u) == 1u && ((playcode & 4u) != 0) == (i == 1)) ? LGL_MEG_ON : LGL_MEG_OFF);
        }
    /* the lettering band: the model, TEMPO, HV-303 (DEVILFISH: the Devil Fish plate, the Gate LED); messages */
    sk_cpy(lg_b.model, df ? "DEVILFISH" : "ORIGINAL", sizeof lg_b.model);
    lg_b.bpm = (uint16_t)sk_bpm(); lg_b.ext = (uint8_t)sk_ext(); lg_b.df = (uint8_t)df;
    lg_b.gate = (uint8_t)((playcode & 3u) != 0 && !(playcode & 0x80u));
    lg_b.trn = tb_bank.transpose;
    if (ui_sec == SEC_LIVE) lg_b.live = (uint8_t)(0x80u | (~tbl_mute & 7u & (tbp_set.on ? 7u : 3u) & (tbd_set.on ? 7u : 5u)) | (tbl.thr | tbl.ease ? 8u : 0u) | (tbg_frz ? 0x10u : 0u));
    if (tbrv.on) {
        lg_b.radio = 1; lg_b.v = tbrv; lg_b.v.seq = 0;   /* (core 0 writes tbrv: no seqlock needed here) */
#ifdef TBR_VIS_C1
        lg_b.vfr = tbr_vis_frame;                    /* (core 1 counts its frames from 1: a new one repaints the band) */
#endif
    }
    tb_hint(lg_b.hint);                          /* v2.2.5: what SEL / REC do on this page */
    if (ui_msg) sk_cpy(lg_b.msg, ui_msg, sizeof lg_b.msg);
    else if (ui_pop_id && !tbrv.on && (pp = param_find((uint8_t)(ui_pop_id - 1u))) != 0 && pp->id != TBX_TEMPO) {
        int on = 0;
        for (i = 0; i < 4; i++) if (PG_PARAM[ui_page][i].id == pp->id) on = 1;
        if (!on) { sk_cpy(lg_b.popn, pp->name, sizeof lg_b.popn); param_text(pp, b); sk_cpy(lg_b.pop, b, sizeof lg_b.pop); }
    }
    /* the keyboard row (the classic skin's key LEDs) / drum pages: the lane's 16 steps */
    lg_l.play = 0xFF; lg_l.cur = 0xFF;
    if (ui_page >= PG_DRUMS && ui_page <= PG_DLANE) {
        lg_l.x0x = 1;
        sk_drum_steps(lg_l.steps, ui_page == PG_DSTEP);
        if (tbs.running) lg_l.play = (uint8_t)tbd.pos;
        if (ui_page == PG_DSTEP) lg_l.cur = ui_dstep;
    } else if ((ui_page >= PG_GEN1 && ui_page <= PG_STEP) || ui_page == PG_SEQ || ui_sec == SEC_LIVE) {   /* v2.2 (UX1): the 303 pattern */
        uint8_t cd, pq;
        lg_l.x0x = 2;
        for (i = 0; i < 16; i++) { sk_step_code(p, (uint32_t)i, &cd, &pq); lg_l.steps[i] = cd; }
        if (tbs.running) lg_l.play = tbs.play_step;
        if (ui_page == PG_STEP) lg_l.cur = ui_cursor;
    } else lg_l.keyled = sk_low.keyled;
}
#ifdef DINGHY_HOST
/* host check (TB_FIT_CHECK=1): every page, both models, every value of every control (wide ranges: ends and middle)
 * - each label and value fits its cell in the LARGE skin; then the paint time of a full screen, LARGE and CLASSIC */
#include <time.h>
__attribute__((minsize)) static int32_t lg_fw(const lg_font_t *const *ch, uint32_t n, const char *s, int32_t maxw)   /* drawn width */
{
    return lg_tw(lg_fit(ch, n, s, maxw, 0), s);
}
/* fits = nothing drawn wider than its cell (the neighbours are not touched) */
__attribute__((minsize)) static int lg_cell_fits(const lg_cell_t *c, int32_t cw, int dfl, char *why)
{
    char a[16], b[16];
    int ok;
    int32_t mw = dfl ? cw - 4 : cw - 2, w;
    const char *sp = 0;
    why[0] = 0;
    if (c->kind == LGK_NONE) return 1;
    if (dfl) {
        int32_t j, k = -1;
        w = lg_fw(LG_FIT_DF, LG_N(LG_FIT_DF), c->lab, cw - 2);
        if (lg_tw(&LGF_GD14, c->lab) > cw - 2) {
            for (j = 0; c->lab[j]; j++) if (c->lab[j] == ' ') { k = j; break; }
            if (k < 0) for (j = 0; c->lab[j]; j++) if (c->lab[j] == '/') { k = j + 1; break; }
            if (k >= 0) { int32_t w2; sk_cpy(a, c->lab, (uint32_t)k + 1u); sk_cpy(b, c->lab + k + (c->lab[k] == ' '), 16);
                          w = lg_fw(LG_FIT_DF, LG_N(LG_FIT_DF), a, cw - 2); w2 = lg_fw(LG_FIT_DF, LG_N(LG_FIT_DF), b, cw - 2); if (w2 > w) w = w2; }
        }
    } else if (lg_split(c->lab, cw - 2, a, b) == 2) {
        int32_t w2 = lg_fw(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), b, cw - 2);
        w = lg_fw(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), a, cw - 2); if (w2 > w) w = w2;
    } else w = lg_fw(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), c->lab, cw - 6);
    if (w < 0 || w > cw) { s_cpy(why, "label"); return 0; }
    if (!c->val[0]) return 1;
    lg_fit(LG_FIT_VAL, 4, c->val, mw, &ok);
    sp = lg_vsplit(c->val);
    if (ok) w = lg_fw(LG_FIT_VAL, 4, c->val, mw);
    else if (sp) {
        int32_t w2 = lg_fw(LG_FIT_V16, LG_N(LG_FIT_V16), sp + 1, mw);
        sk_cpy(a, c->val, (uint32_t)(sp - c->val) + 1u);
        w = lg_fw(LG_FIT_V22, LG_N(LG_FIT_V22), a, mw); if (w2 > w) w = w2;
    } else w = lg_fw(LG_FIT_VAL, LG_N(LG_FIT_VAL), c->val, mw);
    if (w < 0 || w > cw) { s_cpy(why, "value"); return 0; }
    return 1;
}
__attribute__((minsize)) static void lg_fit_check(void)
{
    static const char *const MSG[] = {"DROP AT THE NEXT BAR", "DRUMS: RESTORE", "KEYS: MID", "NEW ACID PATTERN", "SAVE: PRESS SAVE AGAIN",
                                      "TRANSPOSE", "BASS ON", "BASS OFF (AMOUNT KEPT)", "v1.4 SAVE: BASS OFF", "v1.3 SAVE: MIGRATED",
                                      "QUEUE CLEARED", "QUEUED: AT PATTERN END", "MELODY EVOLVED", "MELODY RESTORED",
                                      "QUEUED: EVOLVE AT END", "QUEUED: UNDO AT END", "NOTHING TO UNDO", "v1.7 SAVE: MIGRATED",
                                      "GHOST ON", "GHOST OFF", "GHOST FROZEN", "GHOST MOVES", "NEW GHOST SEED", "GHOST MUTATED",   /* v2.1 */
                                      "SCENE A COPIED TO B", "SCENE B COPIED TO A"};
    uint32_t pg, m, i, n = 0, bad = 0;
    int ok;
    char why[8];
    for (m = 0; m < 2; m++)
        for (pg = 0; pg < PG_N; pg++) {
            ui_page = (uint8_t)pg; kn[TBK_MODEL] = (uint8_t)m;
            for (i = 0; i < 4; i++) {
                const tb_param_t *pp = &PG_PARAM[pg][i];
                int32_t v, lo = pp->lo, hi = pp->hi, step = 1, save;
                if (pp->id == TBX_NONE || pp->id == TBK_MODEL || pp->id == TBX_PAT) { lo = hi = -1; }
                if (pp->id == TBX_TEMPO) { lo = 40; hi = 300; step = 260; }
                if (pp->fmt == FMT_RO) lo = hi = -1;
                save = lo >= 0 ? param_get(pp->id) : 0;
                for (v = lo; v <= hi; v += step) {
                    if (v >= 0) param_set(pp, v);
                    sk_build(); lg_build(); n++;
                    if (!lg_cell_fits(&lg_c.c[i], lg_c.w[i], lg_c.dflook, why)) {
                        bad++; if (bad <= 40u) printf("fit: FAIL page %u \"%s\" model %u cell %u (w %u): %s \"%s\" / \"%s\"\n", pg, PG_NAME[pg], m, i, lg_c.w[i], why, lg_c.c[i].lab, lg_c.c[i].val);
                    }
                    if (lo < 0) break;
                }
                if (lo >= 0) param_set(pp, save);
            }
            if (pg == PG_STEP) {                     /* the step editor: every time / accent / slide / pitch shape */
                tb_pat_t *p = ui_pat();
                uint32_t t;
                for (t = 0; t < 3u; t++) {
                    p->time[ui_cursor] = (uint8_t)(t == 0 ? TB_NOTE : t == 1 ? TB_TIE : TB_REST);
                    sk_build(); lg_build(); n++;
                    for (i = 0; i < 4; i++) if (!lg_cell_fits(&lg_c.c[i], lg_c.w[i], 0, why)) { bad++; printf("fit: FAIL STEP cell %u %s \"%s\"\n", i, why, lg_c.c[i].val); }
                }
            }
        }
    for (i = 0; i < sizeof MSG / sizeof MSG[0]; i++) {
        lg_fit(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), MSG[i], 224, &ok); n++;
        if (!ok) { bad++; printf("fit: FAIL message \"%s\"\n", MSG[i]); }
    }
    {   /* the SYSTEM page's device-only read-outs (the host shows "(HOST)"): the widest each can be */
        static const char *const RO[] = {"100% MAX 100%", "100%", "IDLE", "OFF", "2 CORES", "1 CORE LATE", "1 CORE FAIL", "EXT 300.0", "EXT: WAITING", "INT"};
        lg_cell_t c;
        memset(&c, 0, sizeof c); c.kind = LGK_RO; sk_cpy(c.lab, "CPU CORE 0", 16);
        for (i = 0; i < sizeof RO / sizeof RO[0]; i++) {
            sk_cpy(c.val, RO[i], 16); n++;
            if (!lg_cell_fits(&c, 60, 0, why)) { bad++; printf("fit: FAIL SYSTEM read-out \"%s\" (%s)\n", RO[i], why); }
        }
    }
    {   /* v2.2.5: every page plate in every state (stopped / playing / REC, pattern, lane, unsaved, EXT, on / off / frozen / break) is drawn whole on the plate */
        char b[48];
        uint32_t m2, pat, l, e, v, u, wmax = 0;
        char worst[48] = "";
        tb_pat_t *pt = ui_pat();
        pt->len = 16; ui_cursor = 15;
        for (pg = 0; pg < PG_N; pg++) for (m2 = 0; m2 < 3; m2++) for (pat = 0; pat < 16; pat++) for (l = 0; l < 8; l++) for (e = 0; e < 2; e++) for (v = 0; v < 3; v++) for (u = 0; u < 2; u++) {
            int32_t w;
            ui_page = (uint8_t)pg; ui_rec = m2 == 2; tbs.running = m2 >= 1; tb_bank.cur = (uint8_t)pat; tbs.cur_pat = (uint8_t)pat; ui_dlane = (uint8_t)l; ui_unsaved = (uint8_t)u;
            tbd_set.on = tbd_set.drift = (uint8_t)(v & 1); tbd.brk = (uint8_t)v; kn[TBK_MODEL] = (uint8_t)(v & 1); tbp_set.on = (uint8_t)(v & 1); tbg_have = 1; tbg_frz = (uint8_t)(v == 2u);
            tbg_deg = (uint8_t)l; tbg_e.color = (uint8_t)(pat % 6u); tb_gen.scale = (uint8_t)((pat + l) % TBS_N); tb_gen.root = (uint8_t)(pat % 12u);
            tbfx_set.mix = (uint8_t)(v & 1 ? 64 : 0); tbfx_set.s303 = (uint8_t)(v == 2u ? 40 : 0); tbfx_set.eq_on = (uint8_t)(v & 1);
            ui_cursor = (uint8_t)(pat == 15 ? 15 : pat);  pt = ui_pat(); pt->len = 16;
            tb_title(b, (int)e); n++;
            w = lg_tw(&LGF_LB14, b);
            if (w > (int32_t)wmax) { wmax = (uint32_t)w; s_cpy(worst, b); }
            if (w < 0 || 3 + w + 10 > 238) { bad++; if (bad < 40u) printf("fit: FAIL title \"%s\"\n", b); }
        }
        printf("fit: widest page plate over every state: %u px, \"%s\" (the plate may reach 228)\n", wmax, worst);
        ui_rec = 0; tbs.running = 0; tb_bank.cur = 0; tbs.cur_pat = 0; ui_unsaved = 0; ui_dlane = 0; tbd.brk = 0; tbg_frz = 0; tbp_set.on = 0; tbd_set.on = 1; tbd_set.drift = 0; kn[TBK_MODEL] = 0; ui_cursor = 0; ui_dlane = 0;
        tbfx_set.mix = 0; tbfx_set.s303 = 0; tbfx_set.eq_on = 0;
    }
    {   /* v2.2.5: every hint line (both models, REC, EVOLVE, scene) is whole glyphs and fits the Devil Fish plate (116 px) */
        char h[40];
        uint32_t mo, rc, ev, ed, kk, hmax = 0;
        char hw[40] = "";
        for (kk = 0; kk < 1u + TB_KEYS101; kk++)   /* (v2.2.13 FM-1: also with the keys on the 101) */
        for (pg = 0; pg < PG_N; pg++) for (mo = 0; mo < 2; mo++) for (rc = 0; rc < 2; rc++) for (ev = 0; ev < 2; ev++) for (ed = 0; ed < 2; ed++) {
            int32_t w;
#if TB_KEYS101
            ui_keys101 = (uint8_t)kk;
#endif
            ui_page = (uint8_t)pg; kn[TBK_MODEL] = (uint8_t)mo; ui_rec = (uint8_t)rc; tb_evo_on = (uint8_t)ev; tbp_set.edit = (uint8_t)ed; ui_sec = SEC_PAT;
            tb_hint(h); n++;
            if (!h[0]) continue;
            w = lg_tw(&LGF_BC14, h);
            if (w > (int32_t)hmax) { hmax = (uint32_t)w; s_cpy(hw, h); }
            if (w < 0 || w > 116 || s_len(h) > 25u) { bad++; if (bad < 40u) printf("fit: FAIL hint \"%s\" (%d px)\n", h, (int)w); }
        }
        printf("fit: widest hint line: %u px, \"%s\" (the plate takes 116)\n", hmax, hw);
        ui_rec = 0; tb_evo_on = 0; tbp_set.edit = 0; kn[TBK_MODEL] = 0; ui_sec = 0;
#if TB_KEYS101
        ui_keys101 = 0;
#endif
    }
    {   /* the STEP EDIT plate with the cursor: the widest (16/16, REC, P16, EXT) */
        tb_pat_t *p = ui_pat();
        ui_page = PG_STEP; ui_cursor = 15; p->len = 16; p->trip = 0; n++; ui_rec = 1; tb_bank.cur = 15; tbs.cur_pat = 15; p = ui_pat(); p->len = 16;
        tbc_mode = TBC_EXT; tbc.T = 1000;
        sk_build(); lg_build();
        printf("fit: widest STEP EDIT plate: \"%s\"\n", lg_h.title);
        if (3 + lg_tw(&LGF_LB14, lg_h.title) + 10 > 238) { bad++; printf("fit: FAIL title \"%s\"\n", lg_h.title); }
        tbc_mode = TBC_AUTO; tbc.T = 0; ui_cursor = 0; ui_rec = 0;
    }
    ui_rec = 0; tb_bank.cur = 0; tbs.cur_pat = 0;
    printf("fit: %u label / value / title / message checks, %u fail: %s\n", n, bad, bad ? "FAIL" : "PASS");
    {   /* paint time of the full screen (6 bands) on the host, home page and Devil Fish home (v2.2: LARGE only) */
        uint32_t r;
        for (m = 0; m < 2; m++) {
            clock_t c0 = clock();
            ui_page = PG_PANEL_A; kn[TBK_MODEL] = (uint8_t)m;
            for (r = 0; r < 200u; r++) { sk_build(); lg_build(); lg_paint_bands(0x3F); }
            printf("paint (host CPU, full screen, %s HOME): LARGE %.3f ms\n", m ? "DEVILFISH" : "ORIGINAL", (double)(clock() - c0) / CLOCKS_PER_SEC / 200.0 * 1e3);
        }
        kn[TBK_MODEL] = 0;
    }
    {   /* SH-101 slider pages (mockup check): every label, legend and value of every control at every value fits its place; paint time */
        uint32_t pg, i, v, r, nchk = 0, nbad = 0;
        int32_t maxlab = 0, maxval = 0, maxleg = 0;
        for (pg = 0; pg < 9u; pg++)
            for (i = 0; i < 4u; i++) {
                const tb_param_t *q = &PG_PARAM[PG_SH1 + pg][i];
                char a2[16], b2[16];
                if (q->id == TBX_NONE) continue;
                ui_sec = SEC_101; ui_page = (uint8_t)(PG_SH1 + pg);
                for (v = (uint32_t)q->lo; v <= (uint32_t)q->hi; v += (q->hi - q->lo > 12 ? (q->hi - q->lo) / 12u : 1u)) {
                    const lg_cell_t *c;
                    int ok;
                    int32_t w;
                    t101_pset(q->id - TBX_H0, (int)v); sk_build(); lg_build();
                    c = &lg_c.c[i]; nchk++;
                    { const char *lb = c->n < 34u && SL_LAB[c->n] ? SL_LAB[c->n] : c->lab;   /* the label as drawn (tb303_slider.c) */
                      int32_t k2 = 0;
                      w = 0;
                      if (lb[0] != '~') {
                          while (lb[k2] && lb[k2] != '|') k2++;
                          if (lb[k2]) { int32_t w1, w2; sk_cpy(a2, lb, (uint32_t)k2 + 1u); w1 = lg_tw(&LGF_BC14, a2); w2 = lg_tw(&LGF_BC14, lb + k2 + 1); w = w1 > w2 ? w1 : w2; }
                          else if (lg_split(lb, 58, a2, b2) == 2) { int32_t w1 = lg_tw(&LGF_BC14, a2), w2 = lg_tw(&LGF_BC14, b2); w = w1 > w2 ? w1 : w2; }
                          else { lg_fit(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), lb, 56, &ok); w = ok ? 0 : 99; }
                      }
                      if (w < 0 || w > 59) { nbad++; printf("slfit: FAIL label \"%s\" %d px\n", lb, (int)w); }
                      if (w > maxlab) maxlab = w; }
                    lg_fit(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), c->val, 52, &ok);
                    w = lg_tw(lg_fit(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), c->val, 52, 0), c->val);
                    if (!ok || w < 0) { nbad++; printf("slfit: FAIL value \"%s\" %d px\n", c->val, (int)w); }
                    if (w > maxval) maxval = w;
                }
            }
        for (i = 0; i < sizeof SL_SW / sizeof SL_SW[0]; i++) {
            uint32_t k;
            for (k = 0; k < SL_SW[i].n; k++) {
                char a2[12]; const char *s2 = SL_SW[i].leg[k]; int32_t kk = 0, w1, w2;
                while (s2[kk] && s2[kk] != '|') kk++;
                sk_cpy(a2, s2, (uint32_t)kk + 1u);
                w1 = lg_tw(&LGF_BC14, a2); w2 = s2[kk] ? lg_tw(&LGF_BC14, s2 + kk + 1) : 0;
                if (w2 > w1) w1 = w2;
                if (w1 < 0 || w1 > 34 - (SL_SW[i].icon == 1 ? 6 : 0)) { nbad++; printf("slfit: FAIL legend \"%s\" %d px\n", s2, (int)w1); }
                if (w1 > maxleg) maxleg = w1;
            }
        }
        printf("slfit: %u slider-page checks, %u fail (widest label half %d px of 59, value %d of 52, legend %d of 34 (26 with the icon)): %s\n", nchk, nbad, (int)maxlab, (int)maxval, (int)maxleg, nbad ? "FAIL" : "PASS");
        bad += nbad;
        for (pg = 0; pg < 9u; pg++) {
            clock_t c0 = clock();
            ui_sec = SEC_101; ui_page = (uint8_t)(PG_SH1 + pg);
            for (r = 0; r < 2000u; r++) { sk_build(); lg_build(); lg_paint_bands(0x3F); }
            printf("paint (host CPU, full screen, 101 page %u): %.3f ms\n", pg + 1u, (double)(clock() - c0) / CLOCKS_PER_SEC / 2000.0 * 1e3);
        }
        ui_sec = 0;
    }
    exit(bad ? 1 : 0);
}
#endif
