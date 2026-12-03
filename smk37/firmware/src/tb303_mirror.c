/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 screen mirror over USB-MIDI (v1.3-3030). It is compatible on the wire with fm1-base's mirror, so the
 * iPhone app FM1Mirror (davidpryan/FM1Mirror), fm1-base's tools/fm1_mirror.py and its web mirror page can show the
 * 240 x 240 screen.
 *
 * This is an independent implementation, written from the protocol as described in fm1-base docs/COMPANION.md,
 * device/mirror.c's header comment and the FM1Mirror README. It is not a copy of fm1-base's MPL-2.0 code, so this
 * GPL-3.0-only tree stays single-licence. The format (the framing, the commands and the pixel code) is a protocol;
 * the code here is our own.
 *
 * Framing (the M-UPGRADE update's): F0 pack7(00 59 cmd len24le body ~sum8(body)) F7. pack7 is 8-to-7, LSB first.
 *   host -> device  0x50 [op]  0 off; 1 on, which is also the keep-alive (at least every 6 s or the mirror goes off);
 *                              2 refresh (on, and the whole screen sent again). Any other op only gets the hello.
 *   device -> host  0x50 hello [version, on, 239, 239]. Every 0x50 is answered with one.
 *                   0x51 rect  [x, y, w, h, seq, pixel code...]
 *                   0x52 fill  [x, y, w, h, seq, colour hi, colour lo]
 *   seq counts rects and fills mod 256, so the viewer sees a gap and asks for a refresh (0x50 2).
 * The hello's version is 1: the screen only. fm1-base's 2..5 add the panel remote (0x54), input reports (0x53) and
 * the events mode, which this build does not have; its web page greys out "Control" below version 2.
 *
 * Pixel code (logical RGB565). Per frame the state starts as: current colour 0, a 64-entry cache all 0.
 *   0nnnnnnn          n + 1 more pixels of the current colour
 *   10iiiiii          current = cache[i], one pixel of it
 *   11nnnnnn hi lo    current = hi << 8 | lo, stored at cache[((c * 40503) >> 10) & 63], n + 1 pixels of it
 *
 * How it works here:
 *  - A shadow copy of the screen (tbm_fb, in .pool) is kept by the lcd_blit / lcd_fill hooks, always, mirror on or
 *    off. That costs one copy of what is drawn, in the main loop.
 *  - With the mirror on, rows that were drawn are marked dirty. tbm_step (main loop) hashes each dirty full-width
 *    row in 8 segments of 30 px (FNV-1a) and sends only the segments that changed since the viewer had them, as
 *    rects of up to MROWS rows sharing one segment span.
 *  - A rect is built whole and goes into the mirror TX ring (usb.c, 4 KB) only if it fits. If it does not, it waits
 *    for the next pass, built again from the shadow. Because a shadow exists, nothing is lost and the app never has
 *    to redraw for the mirror. (fm1-base has no framebuffer, so it drops and asks the app to repaint.)
 *  - lcd_fill sends a 0x52 fill frame at once if it fits, otherwise its rows are left dirty.
 *  - Off when asked, after 6 s without a keep-alive, when the USB link changes (unplug, a bus reset, another host),
 *    and when an update starts (platform.c).
 * Main loop only: never called from the audio interrupt.
 *
 * Hooks the includer defines first:
 *   uint32_t tbm_ms(void)            milliseconds
 *   int tbm_link(void)               -1 no USB host; else a number that changes with each new connection
 *   int tbm_busy(void)               nothing can be sent now (bus suspended)
 *   uint32_t tbm_room(void)          bytes free in the mirror TX ring
 *   void tbm_put(const uint8_t *, n) one whole F0..F7 frame into the ring (tbm_room checked)
 *   int tbm_ctl(const uint8_t *, n)  one whole F0..F7 reply on the control (SysEx) path, 0 sent */
#ifndef TBM_BSS
#define TBM_BSS __attribute__((section(".bss.mr")))
#endif
#ifndef TBM_POOL
#define TBM_POOL __attribute__((section(".pool")))
#endif
#define TBM_REQ 0x50u
#define TBM_RECT 0x51u
#define TBM_FILL 0x52u
#define TBM_VERSION 1u
#define TBM_W 240u
#define TBM_H 240u
#define TBM_SEGW 30u
#define TBM_NSEG (TBM_W / TBM_SEGW)
#define TBM_MROWS 16u                                  /* rows a rect may carry */
#define TBM_CAP 256u                                   /* pixel-code bytes before a rect is closed (one row more at most) */
#define TBM_ROWMAX (3u * TBM_W)                        /* one row's code at worst */
#define TBM_TIMEOUT_MS 6000u
#define TBM_MSG_MAX (6u + 5u + TBM_CAP + TBM_ROWMAX + 1u)
#define TBM_WIRE_MAX (2u + (TBM_MSG_MAX * 8u + 6u) / 7u)
#define TBM_HASH(c) ((((uint32_t)(c) * 40503u) >> 10) & 63u)

static uint16_t tbm_fb[TBM_W * TBM_H] TBM_POOL;          /* the screen as drawn: logical RGB565 */
static uint32_t tbm_seg[TBM_H][TBM_NSEG] TBM_POOL;       /* what the viewer has: each row's segment hashes */
static uint8_t tbm_msg[TBM_MSG_MAX] TBM_POOL;
static uint8_t tbm_wire[TBM_WIRE_MAX] TBM_POOL;
static struct {
    uint8_t on, seq, cur_set;
    int link;
    uint32_t heard;
    uint32_t known[(TBM_H + 31u) / 32u];               /* row r's hashes in tbm_seg are the viewer's */
    uint32_t dirty[(TBM_H + 31u) / 32u];               /* row r was drawn since it was last checked */
    uint16_t cache[64], cur;
    uint32_t pos;
    uint32_t bytes, frames, rects, fills, rows, waits, offs; /* counters (tests, the report) */
} tbm TBM_BSS;

static int tbm_bit(const uint32_t *m, uint32_t r) { return (int)(m[r >> 5] >> (r & 31u) & 1u); }
static void tbm_setb(uint32_t *m, uint32_t r, int on)
{
    if (on) m[r >> 5] |= 1u << (r & 31u);
    else m[r >> 5] &= ~(1u << (r & 31u));
}

static uint32_t tbm_pack7(const uint8_t *in, uint32_t n, uint8_t *out)   /* 8-to-7, LSB first */
{
    uint32_t acc = 0, nb = 0, o = 0;
    while (n--) {
        acc |= (uint32_t)*in++ << nb;
        for (nb += 8u; nb >= 7u; nb -= 7u) { out[o++] = (uint8_t)(acc & 0x7Fu); acc >>= 7; }
    }
    if (nb) out[o++] = (uint8_t)(acc & 0x7Fu);
    return o;
}
/* tbm_msg[6 .. 6+n) holds the body: add the header and the sum, pack into tbm_wire; returns the wire length */
__attribute__((minsize)) static uint32_t tbm_seal(uint32_t cmd, uint32_t n)
{
    uint32_t i, s = 0, w;
    tbm_msg[0] = 0; tbm_msg[1] = 0x59; tbm_msg[2] = (uint8_t)cmd;
    tbm_msg[3] = (uint8_t)n; tbm_msg[4] = (uint8_t)(n >> 8); tbm_msg[5] = (uint8_t)(n >> 16);
    for (i = 0; i < n; i++) s += tbm_msg[6 + i];
    tbm_msg[6 + n] = (uint8_t)~s;
    tbm_wire[0] = 0xF0;
    w = 1u + tbm_pack7(tbm_msg, 7u + n, tbm_wire + 1);
    tbm_wire[w++] = 0xF7;
    return w;
}
static uint32_t tbm_fnv(const uint16_t *p, uint32_t n)
{
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *p++) * 16777619u;
    return h;
}
static int tbm_send(uint32_t w)                       /* 1 sent, 0 no room now */
{
    if (tbm_busy() || tbm_room() < w) return 0;
    tbm_put(tbm_wire, w);
    tbm.bytes += w;
    tbm.frames++;
    tbm.seq++;
    return 1;
}
static void tbm_op(uint32_t b) { tbm_msg[tbm.pos++] = (uint8_t)b; }
static void tbm_code_row(const uint16_t *px, uint32_t w)
{
    uint32_t i = 0;
    while (i < w) {
        uint32_t c = px[i], n = 1, k, m;
        while (i + n < w && px[i + n] == c) n++;
        i += n;
        if (c != tbm.cur) {
            k = TBM_HASH(c);
            if (tbm.cache[k] == c) { tbm_op(0x80u | k); n--; }
            else {
                m = n > 64u ? 64u : n;
                tbm_op(0xC0u | (m - 1u)); tbm_op(c >> 8); tbm_op(c & 0xFFu);
                tbm.cache[k] = (uint16_t)c;
                n -= m;
            }
            tbm.cur = (uint16_t)c;
        }
        for (; n; n -= m) { m = n > 128u ? 128u : n; tbm_op(m - 1u); }
    }
}
/* row y's segment hashes into h; the changed span s0..s1 against what the viewer has; 0: nothing changed */
static int tbm_span(uint32_t y, uint32_t *h, uint32_t *s0, uint32_t *s1)
{
    uint32_t i, known = (uint32_t)tbm_bit(tbm.known, y);
    *s0 = TBM_NSEG; *s1 = 0;
    for (i = 0; i < TBM_NSEG; i++) {
        h[i] = tbm_fnv(&tbm_fb[y * TBM_W + i * TBM_SEGW], TBM_SEGW);
        if (!known || h[i] != tbm_seg[y][i]) { if (*s0 == TBM_NSEG) *s0 = i; *s1 = i; }
    }
    return *s0 < TBM_NSEG;
}
/* send the dirty rows' changes while the ring has room (main loop) */
static void tbm_flush(void)
{
    static uint32_t hh[TBM_MROWS][TBM_NSEG] TBM_POOL;
    uint32_t y = 0, h[TBM_NSEG], s0, s1;
    if (!tbm.on || tbm_busy()) return;
    while (y < TBM_H) {
        uint32_t m0, m1, y0, rows = 0, fx, fw, k, w;
        if (!tbm.dirty[y >> 5]) { y = (y | 31u) + 1u; continue; }
        if (!tbm_bit(tbm.dirty, y)) { y++; continue; }
        if (!tbm_span(y, h, &s0, &s1)) { tbm_setb(tbm.dirty, y, 0); y++; continue; }
        m0 = s0; m1 = s1; y0 = y;
        fx = m0 * TBM_SEGW; fw = (m1 + 1u - m0) * TBM_SEGW;
        tbm.pos = 11; tbm.cur = 0;
        for (k = 0; k < 64u; k++) tbm.cache[k] = 0;
        for (;;) {
            uint32_t at = tbm.pos;
            tbm_code_row(&tbm_fb[y * TBM_W + fx], fw);
            if (rows && tbm.pos - 11u > TBM_CAP) { tbm.pos = at; break; }
            for (k = 0; k < TBM_NSEG; k++) hh[rows][k] = h[k];
            rows++; y++;
            if (rows >= TBM_MROWS || y >= TBM_H || tbm.pos - 11u > TBM_CAP || !tbm_bit(tbm.dirty, y)) break;
            if (!tbm_span(y, h, &s0, &s1)) break;      /* (unchanged: left dirty, cleared on the next look) */
            if (s0 < m0 || s1 > m1) break;             /* changed elsewhere: the next rect's */
        }
        tbm_msg[6] = (uint8_t)fx; tbm_msg[7] = (uint8_t)y0; tbm_msg[8] = (uint8_t)fw; tbm_msg[9] = (uint8_t)rows;
        tbm_msg[10] = tbm.seq;
        w = tbm_seal(TBM_RECT, tbm.pos - 6u);
        if (!tbm_send(w)) { tbm.waits++; return; }    /* no room: these rows stay dirty, built again next pass */
        tbm.rects++; tbm.rows += rows;
        for (k = 0; k < rows; k++) {
            uint32_t i;
            for (i = 0; i < TBM_NSEG; i++) tbm_seg[y0 + k][i] = hh[k][i];
            tbm_setb(tbm.known, y0 + k, 1);
            tbm_setb(tbm.dirty, y0 + k, 0);
        }
    }
}

/* lcd_blit's hook: rows y .. y+h-1 of w pixels from x, in the panel's byte order (swapped) */
static void tbm_lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t r, i, cw;
    if (!w || !h || x >= TBM_W || y >= TBM_H) return;
    cw = x + w > TBM_W ? TBM_W - x : w;
    for (r = 0; r < h && y + r < TBM_H; r++) {
        const uint16_t *s = px + r * w;
        uint16_t *d = &tbm_fb[(y + r) * TBM_W + x];
        for (i = 0; i < cw; i++) d[i] = (uint16_t)(s[i] >> 8 | s[i] << 8);
        if (tbm.on) tbm_setb(tbm.dirty, y + r, 1);
    }
}
/* lcd_fill's hook (logical colour c) */
static void tbm_lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t r, i, hs, sent = 0;
    if (!w || !h || x >= TBM_W || y >= TBM_H) return;
    if (x + w > TBM_W) w = TBM_W - x;
    if (y + h > TBM_H) h = TBM_H - y;
    for (r = y; r < y + h; r++)
        for (i = x; i < x + w; i++) tbm_fb[r * TBM_W + i] = c;
    if (!tbm.on) return;
    tbm_msg[6] = (uint8_t)x; tbm_msg[7] = (uint8_t)y; tbm_msg[8] = (uint8_t)w; tbm_msg[9] = (uint8_t)h;
    tbm_msg[10] = tbm.seq; tbm_msg[11] = (uint8_t)(c >> 8); tbm_msg[12] = (uint8_t)c;
    if (tbm_send(tbm_seal(TBM_FILL, 7))) { sent = 1; tbm.fills++; }
    for (hs = 2166136261u, i = 0; i < TBM_SEGW; i++) hs = (hs ^ c) * 16777619u;
    for (r = y; r < y + h; r++) {
        if (sent && x == 0u && w == TBM_W) {           /* whole rows: the viewer has them exactly */
            for (i = 0; i < TBM_NSEG; i++) tbm_seg[r][i] = hs;
            tbm_setb(tbm.known, r, 1);
            tbm_setb(tbm.dirty, r, 0);
            continue;
        }
        if (sent && tbm_bit(tbm.known, r))             /* the segments the fill covers whole: the viewer has them */
            for (i = 0; i < TBM_NSEG; i++)
                if (i * TBM_SEGW >= x && (i + 1u) * TBM_SEGW <= x + w) tbm_seg[r][i] = hs;
        tbm_setb(tbm.dirty, r, 1);                     /* the rest is checked against the hashes */
    }
}

static void tbm_hello(void)
{
    tbm_msg[6] = TBM_VERSION; tbm_msg[7] = tbm.on; tbm_msg[8] = TBM_W - 1u; tbm_msg[9] = TBM_H - 1u;
    (void)tbm_ctl(tbm_wire, tbm_seal(TBM_REQ, 4));
}
static void tbm_all(void)                              /* the viewer knows nothing: every row is sent again */
{
    uint32_t i;
    for (i = 0; i < (TBM_H + 31u) / 32u; i++) { tbm.known[i] = 0; tbm.dirty[i] = 0xFFFFFFFFu; }
}
__attribute__((noinline)) static void tbm_off(void)
{
    if (tbm.on) tbm.offs++;
    tbm.on = 0;
}
/* a request from the host (cmd 0x50, the body's first byte), from ota_service */
static void tbm_cmd(uint32_t op)
{
    int link = tbm_link();
    if (link < 0) return;
    tbm.heard = tbm_ms();
    if (op == 0u) tbm_off();
    else if (op == 1u || op == 2u) {
        if (!tbm.on || op == 2u || link != tbm.link) { tbm.on = 1; tbm.link = link; tbm_all(); }
    }
    tbm_hello();
}
/* the main loop, each pass: off when the host went away; else send what changed */
__attribute__((minsize)) static void tbm_step(void)
{
    if (!tbm.on) return;
    if (tbm_link() != tbm.link || tbm_ms() - tbm.heard > TBM_TIMEOUT_MS) { tbm_off(); return; }
    tbm_flush();
}
