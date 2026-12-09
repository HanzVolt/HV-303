/* SPDX-License-Identifier: GPL-3.0-only */
/* v2.2.9 PROTOTYPE (GUI mockup, scratch tree only): the SH-101 pages drawn as the SH-101's panel: vertical sliders with moving caps,
 * slide switches, a pointer knob with its legends, a POWER button, the section bars. Uses only the LARGE skin's primitives and fonts
 * (lg_box, lg_rbox, lg_disc, lg_line, lg_text...), same band scheme (six 240 x 40 bands, main loop only, never the audio path).
 */
#define SL_BODY   RGB(124, 123, 117)     /* the case */
#define SL_FACE   RGB(92, 93, 87)        /* the panel face (dark grey-olive) */
#define SL_BAR    RGB(72, 72, 68)        /* section bars */
#define SL_LINE   RGB(34, 34, 32)        /* the thin dividing lines */
#define SL_LEG    RGB(236, 236, 230)     /* legends and scale marks */
#define SL_WHITE  RGB(236, 236, 230)
#define SL_SLOT   RGB(14, 14, 16)
#define SL_SLOT_L RGB(60, 60, 58)
#define SL_CAP    RGB(33, 32, 35)
#define SL_CAP_L  RGB(84, 84, 86)
#define SL_CAP_R  RGB(58, 58, 60)
#define SL_ORANGE RGB(246, 142, 44)
#define SL_GREEN  RGB(98, 208, 112)
#define SL_YELLOW RGB(250, 208, 72)
#define SL_KEYW   RGB(232, 230, 220)
#define SL_KEYB   RGB(26, 26, 28)
#define SL_WELL   RGB(18, 18, 20)
enum { SLC_OR, SLC_GN, SLC_YL };
/* page layout: section bars (x, width, name), up to 4 per page; 240 px = 4 columns of 60 */
typedef struct { uint8_t x, w; const char *n; } sl_bar_t;
static const sl_bar_t SL_BARS[9][4] = {       /* the panel's printed section names (photo, OM contents p.3): POWER, VOLUME, ARPEGGIO, VCO ... */
    {{0, 60, "POWER"}, {60, 60, "VOLUME"}, {120, 60, "ARPEGGIO"}, {180, 60, "VCO"}},
    {{0, 240, "SEQUENCER"}},
    {{0, 240, "SOURCE MIXER"}},
    {{0, 120, "VCO"}, {120, 60, "MIXER"}, {180, 60, "TUNE"}},
    {{0, 240, "VCF"}},
    {{0, 240, "ENV"}},
    {{0, 60, "ENV"}, {60, 60, "VCA"}, {120, 120, "MODULATOR"}},
    {{0, 60, "VCO"}, {60, 60, "VCF"}, {120, 120, "PORTAMENTO"}},
    {{0, 120, "ARPEGGIO"}}
};
/* the cells' names: the legend printed on the panel ("" = the section bar above is the legend; "~P" / "~S" = the panel's pulse / saw icons;
 * 0 = no printed legend: the firmware's name; "|" = a second line) */
static const char *const SL_LAB[34] = {
    "", "", "", "RANGE", 0, 0, 0, 0, 0, 0,
    "~P", "~S", "SUB", "NOISE", "PULSE|WIDTH", "PWM|MODE", "SUB OSC", "",
    "FREQ", "RES", "ENV", "KYBD", "A", "D", "S", "R",
    "GATE/TRIG", "", "LFO/CLK|RATE", "WAVE|FORM", "MOD", "MOD", "", ""
};
/* switch legends, top to bottom ("|" = a second line); vals = the setting at each position; icon: 1 SUB OSC square / pulse, 3 LFO WAVE (triangle, square, then the words) */
typedef struct { uint8_t pid, n, vals[4], icon; const char *leg[4]; } sl_sw_t;
static const sl_sw_t SL_SW[] = {
    {2,  4, {0, 1, 2, 3}, 0, {"SEQ", "UP", "DOWN", "U&D"}},
    {3,  4, {0, 1, 2, 3}, 0, {"16'", "8'", "4'", "2'"}},
    {6,  3, {2, 1, 0, 0}, 0, {"32", "16", "8", ""}},
    {7,  3, {3, 2, 1, 0}, 0, {"3", "2", "1", ""}},
    {9,  2, {1, 0, 0, 0}, 0, {"MOVE", "HOME", "", ""}},
    {15, 3, {1, 0, 2, 0}, 0, {"LFO", "MAN", "ENV", ""}},
    {16, 3, {0, 1, 2, 0}, 1, {"1 OCT", "2 OCT", "2 OCT", ""}},
    {26, 3, {1, 0, 2, 0}, 0, {"GATE+|TRIG", "GATE", "LFO", ""}},
    {27, 2, {0, 1, 0, 0}, 0, {"ENV", "GATE", "", ""}},
    {29, 4, {0, 1, 2, 3}, 3, {"", "", "RAND", "NOISE"}},
    {33, 3, {2, 0, 1, 0}, 0, {"AUTO", "OFF", "ON", ""}},
};
#define SL_Y100 118      /* cap centre at 0 */
#define SL_Y10  72       /* cap centre at 10 */
__attribute__((minsize)) static int32_t sl_cy(int32_t fr) { return SL_Y100 - fr * (SL_Y100 - SL_Y10) / 255; }
__attribute__((minsize)) static void sl_cap(int32_t cx, int32_t cy, int32_t w, int32_t h, int col)   /* the black ribbed cap with its coloured line */
{
    int32_t i;
    lg_rbox(P16(cx - w / 2) + 16, P16(cy - h / 2) + 32, P16(cx + w / 2) + 16, P16(cy + h / 2) + 32, 24, RGB(52, 52, 49));   /* shadow */
    lg_rbox(P16(cx - w / 2), P16(cy - h / 2), P16(cx + w / 2), P16(cy + h / 2), 24, SL_CAP);
    lg_box(P16(cx - w / 2) + 24, P16(cy - h / 2) + 8, P16(cx + w / 2) - 24, P16(cy - h / 2) + 24, SL_CAP_L);       /* the lit top edge */
    for (i = 0; i < 3; i++) {
        lg_box(P16(cx - w / 2 + 3), P16(cy - 7 + i * 2), P16(cx + w / 2 - 3), P16(cy - 7 + i * 2) + 16, SL_CAP_R);  /* ribs */
        lg_box(P16(cx - w / 2 + 3), P16(cy + 3 + i * 2), P16(cx + w / 2 - 3), P16(cy + 3 + i * 2) + 16, SL_CAP_R);
    }
    lg_box(P16(cx - w / 2 + 1), P16(cy) - 16, P16(cx + w / 2 - 1), P16(cy) + 16, col == SLC_GN ? SL_GREEN : col == SLC_YL ? SL_YELLOW : SL_ORANGE);
}
__attribute__((minsize)) static void sl_slot(int32_t cx, int32_t y0, int32_t y1)
{
    lg_rbox(P16(cx - 3), P16(y0), P16(cx + 3), P16(y1), 24, SL_SLOT);
    lg_box(P16(cx + 2), P16(y0) + 24, P16(cx + 3), P16(y1) - 24, SL_SLOT_L);
}
__attribute__((minsize)) static void sl_slider(int32_t x, const lg_cell_t *c, int col)       /* x: the column's left edge */
{
    int32_t i, cx = x + 31;
    sl_slot(cx, 63, 127);
    for (i = 0; i <= 10; i++) {                                     /* 0..10 scale: long ticks at 0, 5, 10, as the panel's */
        int32_t y = P16(SL_Y100) - i * P16(SL_Y100 - SL_Y10) / 10, l = (i % 5) ? 6 : 9;
        lg_line(P16(cx - 5 - l), y, P16(cx - 5), y, 16, SL_LEG);
        lg_line(P16(cx + 5), y, P16(cx + 5 + l), y, 16, SL_LEG);
    }
    lg_textc(P16(x + 8), SL_Y100 - 4, &LGF_LB9D, "0", SL_LEG);
    lg_textc(P16(x + 8), sl_cy(128) - 4, &LGF_LB9D, "5", SL_LEG);
    lg_textc(P16(x + 9), SL_Y10 - 4, &LGF_LB9D, "10", SL_LEG);
    sl_cap(cx, sl_cy(c->fr), 22, 19, col);
}
__attribute__((minsize)) static void sl_legend(int32_t x, int32_t yc, const char *s, uint16_t col)   /* one or two lines, left at x, centred on yc */
{
    char a[12];
    int32_t k = 0;
    while (s[k] && s[k] != '|') k++;
    if (!s[k]) { lg_text(x, yc - 4, &LGF_BC14, s, col); return; }
    sk_cpy(a, s, (uint32_t)k + 1u);
    lg_text(x, yc - 10, &LGF_BC14, a, col); lg_text(x, yc + 2, &LGF_BC14, s + k + 1, col);
}
__attribute__((minsize)) static void sl_labicon(int32_t x, int32_t y, int32_t saw)   /* the mixer's printed icons: pulse wave / sawtooth, 16 x 9 */
{
    static const int8_t PU[6][2] = {{0, 9}, {4, 9}, {4, 0}, {12, 0}, {12, 9}, {16, 9}}, SA[5][2] = {{0, 9}, {9, 0}, {9, 9}, {9, 9}, {16, 9}};
    int32_t i, n = saw ? 4 : 5;
    for (i = 0; i < n; i++) {
        const int8_t *a = saw ? SA[i] : PU[i], *b = saw ? SA[i + 1] : PU[i + 1];
        lg_line(P16(x + a[0]), P16(y + a[1]), P16(x + b[0]), P16(y + b[1]), 28, SL_LEG);
    }
}
__attribute__((minsize)) static void sl_icon(int32_t x, int32_t y, int32_t kind)   /* a 6 x 7 square / narrow pulse */
{
    int32_t t = kind == 2 ? 1 : 3;
    lg_line(P16(x), P16(y + 7), P16(x), P16(y), 16, SL_LEG);
    lg_line(P16(x), P16(y), P16(x + t), P16(y), 16, SL_LEG);
    lg_line(P16(x + t), P16(y), P16(x + t), P16(y + 7), 16, SL_LEG);
    lg_line(P16(x + t), P16(y + 7), P16(x + 6), P16(y + 7), 16, SL_LEG);
}
__attribute__((minsize)) static void sl_switch(int32_t x, const lg_cell_t *c, const sl_sw_t *s)   /* a slide switch: the slot, the legends, the cap at the setting */
{
    int32_t i, cx = x + 14, y0 = 72, st = s->n == 4 ? 16 : s->n == 3 ? 22 : 30, pos = 0;
    y0 = 98 - (s->n - 1) * st / 2;
    for (i = 0; i < s->n; i++) if (s->vals[i] == c->pos) pos = i;
    sl_slot(cx, y0 - 8, y0 + (s->n - 1) * st + 8);
    for (i = 0; i < s->n; i++) {
        int32_t y = y0 + i * st;
        lg_line(P16(cx + 5), P16(y), P16(cx + 9), P16(y), 16, SL_LEG);
        sl_legend(x + 24, y, s->leg[i], i == pos ? SL_YELLOW : SL_LEG);
        if (s->icon == 3 && i < 2) {                                 /* LFO WAVE: the panel's triangle and square icons, 12 x 8 */
            static const int8_t WV[2][5][2] = {{{0, 4}, {3, -4}, {9, 4}, {12, -4}, {12, -4}}, {{0, 4}, {0, -4}, {6, -4}, {6, 4}, {12, 4}}};
            int32_t j;
            for (j = 0; j < (i ? 4 : 3); j++)
                lg_line(P16(x + 25 + WV[i][j][0]), P16(y + WV[i][j][1]), P16(x + 25 + WV[i][j + 1][0]), P16(y + WV[i][j + 1][1]), 24, i == pos ? SL_YELLOW : SL_LEG);
        } else if (s->icon == 1) sl_icon(x + 53, y - 3, i == 2 ? 2 : 1);
    }
    sl_cap(cx, y0 + pos * st, 16, 16, SLC_YL);
}
__attribute__((minsize)) static void sl_power(int32_t x, const lg_cell_t *c)   /* the POWER rocker with its red LED */
{
    int32_t cx = x + 30;
    lg_disc(P16(cx), P16(82), 45, c->pos ? LG_LED_ON : LG_LED_OFF);
    lg_rbox(P16(cx - 14), P16(90), P16(cx + 14), P16(112), 32, SL_CAP);
    lg_box(P16(cx - 12), P16(91), P16(cx + 12), P16(91) + 24, SL_CAP_L);
    lg_box(P16(cx - 10), P16(c->pos ? 94 : 103), P16(cx + 10), P16(c->pos ? 99 : 108), SL_CAP_R);
    lg_box(P16(cx - 10), P16(c->pos ? 98 : 107), P16(cx + 10), P16(c->pos ? 98 : 107) + 16, c->pos ? SL_ORANGE : SL_CAP_R);
}
__attribute__((minsize)) static const sl_sw_t *sl_find(uint32_t pid)
{
    uint32_t i;
    for (i = 0; i < sizeof SL_SW / sizeof SL_SW[0]; i++) if (SL_SW[i].pid == pid) return &SL_SW[i];
    return 0;
}
__attribute__((minsize)) static void sl_paint_face(const lg_hdr_t *h, const lg_cells_t *v)   /* bands 0..3 (rows 0..146) */
{
    int32_t i, pg = (int32_t)h->sh - 1;
    sk_fill(0, 0, 240, 23, SL_BODY);
    sk_fill(0, 23, 240, 124, SL_FACE);
    { int32_t w = lg_tw(&LGF_LB14, h->title);                     /* the title chip (as the 303 pages') and the HV-303 lettering */
      lg_box(P16(3), P16(3), P16(3 + w + 10), P16(19), LG_BLK);
      lg_text(8, 6, &LGF_LB14, h->title, LG_WHITE);
      if (3 + w + 10 + 6 <= 236 - LGW_HV101.adv) lg_bm(236 - LGW_HV101.adv, 4, &LGW_HV101, LG_BLK); }
    sk_fill(0, 22, 240, 1, SL_LINE);
    for (i = 0; i < 4 && SL_BARS[pg][i].w; i++) {                  /* section bars and the dividing lines */
        const sl_bar_t *b = &SL_BARS[pg][i];
        lg_box(P16(b->x), P16(23), P16(b->x + b->w), P16(40), SL_BAR);
        lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), P16(b->x + b->w / 2), 27, b->n, b->w - 6, SL_LEG);
        sk_fill(b->x, 23, 1, 124, SL_LINE);
    }
    sk_fill(0, 40, 240, 1, SL_LINE);
    sk_fill(239, 23, 1, 124, SL_LINE);
    for (i = 0; i < 4; i++) {
        const lg_cell_t *c = &v->c[i];
        int32_t x = i * 60, k = c->kind;
        char a[16], b2[16];
        if (k == LGK_NONE) continue;
        if (c->ed) { lg_rbox(P16(x + 3), P16(42), P16(x + 57), P16(146), 48, LG_PATRED); lg_rbox(P16(x + 5), P16(44), P16(x + 55), P16(144), 32, SL_FACE); }
        { const char *lb = c->n < 34u && SL_LAB[c->n] ? SL_LAB[c->n] : c->lab;       /* (the panel's legend, else the firmware's name) */
          int32_t k2 = 0;
          if (lb[0] == '~') sl_labicon(x + 22, 44, lb[1] == 'S');
          else {
              while (lb[k2] && lb[k2] != '|') k2++;
              if (lb[k2]) { sk_cpy(a, lb, (uint32_t)k2 + 1u); lg_textc(P16(x + 30), 43, &LGF_BC14, a, SL_LEG); lg_textc(P16(x + 30), 53, &LGF_BC14, lb + k2 + 1, SL_LEG); }
              else if (lg_split(lb, 58, a, b2) == 2) { lg_textc(P16(x + 30), 43, &LGF_BC14, a, SL_LEG); lg_textc(P16(x + 30), 53, &LGF_BC14, b2, SL_LEG); }
              else lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), P16(x + 30), 48, lb, 56, SL_LEG);
          } }
        if (k == LGK_SLD) sl_slider(x, c, (pg == 2 || c->n == 28) ? SLC_GN : SLC_OR);
        else if (k == LGK_SWT) { const sl_sw_t *s = sl_find(c->n); if (s) sl_switch(x, c, s); }
        else if (k == LGK_PWR) sl_power(x, c);
        { int32_t ok;                                              /* the value: a black well (LCD) or the 303's orange chip when it was just edited */
          const lg_font_t *f = lg_fit(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), c->val, 52, &ok);
          lg_rbox(P16(x + 4), P16(130), P16(x + 56), P16(145), 32, c->ed ? LG_PATRED : SL_WELL);
          lg_textc(P16(x + 30), 133, f, c->val, SL_WHITE); }
    }
}
__attribute__((minsize)) static void sl_paint_band(const lg_band_t *b)   /* rows 147..171: the model, the tempo; a message or a control not on this page */
{
    int32_t w;
    char n[8];
    if (!SK_IN(147, 172)) return;
    sk_fill(0, 147, 240, 25, SL_BODY);
    sk_fill(0, 147, 240, 1, SL_LINE);
    if (b->msg[0] || b->pop[0]) {
        lg_box(P16(4), P16(150), P16(236), P16(170), LG_PATRED);
        lg_box(P16(5), P16(151), P16(235), P16(169), LG_BLK);
        if (b->msg[0]) lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), P16(120), 156, b->msg, 224, LG_WHITE);
        else { char t[34]; s_cpy(t, b->popn); s_cat(t, "  "); s_cat(t, b->pop); lg_fit_text(LG_FIT_LABEL, LG_N(LG_FIT_LABEL), P16(120), 156, t, 224, LG_WHITE); }
        return;
    }
    w = lg_tw(&LGF_LB14, b->model);
    lg_box(P16(4), P16(151), P16(4 + w + 10), P16(167), LG_BLK);
    lg_text(9, 154, &LGF_LB14, b->model, LG_WHITE);
    u2s(n, (int)b->bpm);                                           /* (no "TEMPO" word here: the hint line needs the room) */
    if (b->ext) lg_text(4 + w + 18, 154, &LGF_LB14, "EXT", LG_LED_ON);
    lg_text(4 + w + 18 + (b->ext ? lg_tw(&LGF_LB14, "EXT ") + 2 : 0), 151, &LGF_LB18D, n, LG_INK);
    if (b->hint[0]) lg_text(236 - lg_tw(&LGF_BC14, b->hint), 154, &LGF_BC14, b->hint, LG_INK);
}
__attribute__((minsize)) static void sl_paint_keys(const lg_low_t *l)   /* rows 172..239: one octave of the SH-101's keys (white keys, black keys; lit = the note playing) */
{
    int32_t i;
    if (!SK_IN(172, 240)) return;
    sk_fill(0, 172, 240, 68, SL_BODY);
    sk_fill(0, 172, 240, 1, SL_LINE);
    sk_fill(4, 177, 232, 50, SL_KEYB);
    for (i = 0; i < 8; i++) {                                        /* white keys */
        int32_t x = 5 + i * 29;
        lg_box(P16(x), P16(178), P16(x + 28), P16(226), (l->keyled >> LG_WSEMI[i]) & 1u ? LG_LED_PLAY : SL_KEYW);
        lg_box(P16(x + 28), P16(178), P16(x + 29), P16(226), SL_KEYB);
    }
    for (i = 0; i < 5; i++) {                                        /* black keys */
        int32_t bx = 4 + LG_BPOS[i] * 29;
        lg_box(P16(bx - 9), P16(177), P16(bx + 9), P16(207), (l->keyled >> LG_BSEMI[i]) & 1u ? LG_PATRED : SL_KEYB);
        lg_box(P16(bx - 8), P16(178), P16(bx + 8), P16(178) + 24, SL_CAP_R);
    }
    lg_box(P16(4), P16(228), P16(236), P16(239), LG_BLK);
    for (i = 0; i < 8; i++) { char d[2] = {(char)('1' + i), 0}; lg_textc(P16(4 + i * 29) + 232, 230, &LGF_LB9D, d, LG_PATRED); }
}
