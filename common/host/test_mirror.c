/* SPDX-License-Identifier: GPL-3.0-only */
/* v1.3-3030 screen mirror unit tests (host): tb303_mirror.c with ota.c's update handshake, as platform.c wires them.
 *   gcc -O2 -Wall -std=c11 -I fm1/firmware/src -o /tmp/test_mirror common/host/test_mirror.c && /tmp/test_mirror
 * The decoder here is a second, test-only reading of the pixel code (fm1_mirror.py is the reference in the host
 * GUI tests, tests-host/mirror.sh). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef OTA_IDENTITY
#define OTA_IDENTITY "FM-1_3030"                 /* (SMK: -DOTA_IDENTITY='"SMK-37 Elite_3030"') */
#endif
static void tbm_cmd(uint32_t op);
#define OTA_MIRROR_HOOK tbm_cmd
#define FELUCCA_OTA_DRYRUN 1
#include "ota.c"

/* ---- the fake platform */
static uint32_t now, ring_cap = 4096, ring_used;
static int link_id = 1, busy;
static uint8_t ctl[4096]; static uint32_t ctl_n;
static uint8_t wire[1 << 22]; static uint32_t wire_n;     /* what went into the mirror ring, in order */
static const uint8_t *fq[8]; static uint32_t fq_n[8], fq_len, fq_at;
static uint8_t fq_buf[8][1024];

static int ota_wire_send(const uint8_t *p, uint32_t n) { memcpy(ctl + ctl_n, p, n); ctl_n += n; return 0; }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { if (fq_at >= fq_len) return 0; *p = fq[fq_at]; *n = fq_n[fq_at]; return 1; }
static void ota_frame_done(void) { fq_at++; }
static uint32_t ota_now_ms(void) { return now; }
static void ota_idle(void) { now++; }
static int ota_erase(uint32_t off) { (void)off; return 0; }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return 0; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { (void)off; memset(p, 0xFF, n); return 0; }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; }

static uint32_t tbm_ms(void) { return now; }
static int tbm_link(void) { return link_id; }
static int tbm_busy(void) { return busy; }
static uint32_t tbm_room(void) { return ring_cap - ring_used; }
static void tbm_put(const uint8_t *p, uint32_t n) { memcpy(wire + wire_n, p, n); wire_n += n; ring_used += n; }
static int tbm_ctl(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
#define TBM_BSS
#define TBM_POOL
#include "tb303_mirror.c"

static int fails, passes;
#define CHECK(c, ...) do { if (c) passes++; else { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* host -> device: queue frames for ota_service / ota_read (7-bit bytes between F0 and F7) */
static void host_frame(uint32_t cmd, const uint8_t *body, uint32_t n)
{
    uint8_t m[700]; uint32_t i, s = 0, w;
    m[0] = 0; m[1] = 0x59; m[2] = (uint8_t)cmd; m[3] = (uint8_t)n; m[4] = (uint8_t)(n >> 8); m[5] = (uint8_t)(n >> 16);
    for (i = 0; i < n; i++) { m[6 + i] = body[i]; s += body[i]; }
    m[6 + n] = (uint8_t)~s;
    w = ota_pack7(m, 7 + n, fq_buf[fq_len]);
    fq[fq_len] = fq_buf[fq_len]; fq_n[fq_len] = w; fq_len++;
}
static void host_reset(void) { fq_len = fq_at = 0; }

/* device -> host: split a byte stream into messages; returns count; each decoded into dec[k] (len dl[k]), 0 bad */
static uint8_t dec[20000][800]; static uint32_t dl[20000];
static uint32_t split(const uint8_t *p, uint32_t n)
{
    uint32_t k = 0, i = 0;
    while (i < n) {
        uint32_t j = i + 1, d, s = 0, q;
        if (p[i] != 0xF0) { printf("stray byte\n"); return 0; }
        while (p[j] != 0xF7) j++;
        d = ota_unpack7(p + i + 1, j - i - 1, dec[k], sizeof dec[k]);
        for (q = 6; q + 1 < d; q++) s += dec[k][q];
        dl[k] = (d >= 7 && dec[k][0] == 0 && dec[k][1] == 0x59 && ota_rd24(dec[k] + 3) + 7 == d && (uint8_t)~s == dec[k][d - 1]) ? d : 0;
        k++; i = j + 1;
    }
    return k;
}

/* a test-only viewer: applies 0x51 / 0x52 to its own screen, checks seq */
static uint16_t view[240 * 240]; static int view_seq = -1, view_gaps;
static uint32_t view_apply(const uint8_t *p, uint32_t n)
{
    uint32_t k, cnt = split(p, n), rect = 0;
    for (k = 0; k < cnt; k++) {
        const uint8_t *b = dec[k] + 6; uint32_t x, y, w, h, i, j, pos = 5, end = dl[k] - 7;
        if (!dl[k]) { fails++; printf("FAIL bad frame %u\n", k); continue; }
        if (dec[k][2] != 0x51 && dec[k][2] != 0x52) continue;
        x = b[0]; y = b[1]; w = b[2] ? b[2] : 256; h = b[3] ? b[3] : 256;
        if (view_seq >= 0 && b[4] != (uint8_t)(view_seq + 1)) view_gaps++;
        view_seq = b[4];
        if (dec[k][2] == 0x52) {
            uint16_t c = (uint16_t)(b[5] << 8 | b[6]);
            for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) view[j * 240 + i] = c;
        } else {
            uint16_t cache[64] = {0}, cur = 0; uint32_t at = 0, left = 0;
            rect++;
            for (;;) {
                if (!left) {
                    uint32_t op;
                    if (pos >= end) break;
                    op = b[pos++];
                    if (op < 0x80) left = op + 1;
                    else if (op < 0xC0) { cur = cache[op & 63]; left = 1; }
                    else { cur = (uint16_t)(b[pos] << 8 | b[pos + 1]); pos += 2; cache[TBM_HASH(cur)] = cur; left = (op & 63) + 1; }
                }
                if (at >= w * h) { fails++; printf("FAIL rect overrun\n"); break; }
                view[(y + at / w) * 240 + x + at % w] = cur; at++; left--;
            }
            if (at != w * h) { fails++; printf("FAIL rect short %u of %u\n", at, w * h); }
        }
    }
    return rect;
}
/* run main-loop passes until the ring has nothing new; the "USB" drains the ring fully between passes */
static uint32_t applied;                                  /* wire bytes the viewer has seen */
static uint32_t pump(int passes_max)
{
    uint32_t start = applied, done = applied;
    while (passes_max--) {
        uint32_t before = wire_n;
        tbm_step();
        view_apply(wire + done, wire_n - done); done = applied = wire_n;
        ring_used = 0;
        if (wire_n == before && !busy) { int r, any = 0; for (r = 0; r < 8; r++) any |= tbm.dirty[r] != 0; if (!any) break; }
        now++;
        if (now % 2000u == 0 && tbm.on) tbm_cmd(1);   /* the app's keep-alive, every 2 s */
    }
    return wire_n - start;
}
static int same(void) { return !memcmp(view, tbm_fb, sizeof view); }
static void blit_logical(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *lg)
{
    static uint16_t sw[240 * 240]; uint32_t i;
    for (i = 0; i < w * h; i++) sw[i] = (uint16_t)(lg[i] >> 8 | lg[i] << 8);   /* as gfx.c hands lcd_blit */
    tbm_lcd_blit(x, y, w, h, sw);
}

int main(void)
{
    uint32_t i, n, k;
    static uint16_t pic[240 * 240];
    uint8_t body[640], out[800], back[800];

    /* 1. pack7 / the framing: fm1-base tools/fm1_backup.frame(0x50, b'\x02') == F0 00 32 41 0A 00 00 00 01 7D 01 F7 */
    {
        static const uint8_t want[] = {0xF0, 0x00, 0x32, 0x41, 0x0A, 0x00, 0x00, 0x00, 0x01, 0x7D, 0x01, 0xF7};
        tbm_msg[6] = 2; n = tbm_seal(0x50, 1);
        CHECK(n == sizeof want && !memcmp(tbm_wire, want, n), "pack7 vector 0x50/2");
        CHECK(tbm_msg[7] == 0xFD, "checksum of [02] is FD");
    }
    srand(303);
    for (k = 0; k < 300; k++) {
        uint32_t len = 1 + (uint32_t)rand() % 640, a, b;
        for (i = 0; i < len; i++) body[i] = (uint8_t)rand();
        a = tbm_pack7(body, len, out); b = ota_pack7(body, len, back);
        CHECK(a == b && !memcmp(out, back, a) && a == (len * 8 + 6) / 7, "pack7 == ota_pack7, len %u", len);
        for (i = 0; i < a; i++) if (out[i] & 0x80) break;
        CHECK(i == a, "pack7 7-bit clean");
        CHECK(ota_unpack7(out, a, back, sizeof back) >= len && !memcmp(back, body, len), "pack7 round trip %u", len);
    }
    /* 2. checksum and len24 on a long body */
    for (i = 0; i < 600; i++) tbm_msg[6 + i] = (uint8_t)(i * 7);
    n = tbm_seal(0x51, 600);
    CHECK(split(tbm_wire, n) == 1 && dl[0] == 607 && dec[0][3] == 0x58 && dec[0][4] == 2 && dec[0][5] == 0, "len24 600 + ~sum");
    tbm_wire[5] ^= 1; split(tbm_wire, n); CHECK(dl[0] == 0, "corrupted frame fails the sum");

    /* 3. hello */
    ctl_n = 0; tbm_cmd(1);
    {
        uint8_t m[11] = {0, 0x59, 0x50, 4, 0, 0, 1, 1, 239, 239, (uint8_t)~(1 + 1 + 239 + 239)}, w[16];
        w[0] = 0xF0; n = 1 + ota_pack7(m, 11, w + 1); w[n++] = 0xF7;
        CHECK(ctl_n == n && !memcmp(ctl, w, n), "hello [1, 1, 239, 239]");
    }
    CHECK(tbm.on == 1, "op 1 turns on");
    ctl_n = 0; tbm_cmd(0); split(ctl, ctl_n);
    CHECK(!tbm.on && dl[0] == 11 && dec[0][2] == 0x50 && dec[0][6] == 1 && dec[0][7] == 0, "op 0 off, hello says off");
    ctl_n = 0; tbm_cmd(9); split(ctl, ctl_n);
    CHECK(!tbm.on && dl[0] == 11 && dec[0][7] == 0, "unknown op: hello only");
    link_id = -1; ctl_n = 0; tbm_cmd(1); CHECK(!tbm.on && ctl_n == 0, "no USB host: no reply");
    link_id = 1;

    /* 4. timeout 6 s, keep-alive */
    now = 1000; tbm_cmd(1);
    tbm_step(); CHECK(tbm.on, "on at 0 s");
    now = 6999; tbm_step(); CHECK(tbm.on, "on at 5.999 s");
    tbm_cmd(1); now = 12999; tbm_step(); CHECK(tbm.on, "keep-alive at 5.999 s: on 6.000 s after it");
    now = 13000; tbm_step(); CHECK(!tbm.on, "off 6.001 s after the last keep-alive");
    /* 5. link change */
    tbm_cmd(1); link_id = 2; tbm_step(); CHECK(!tbm.on, "off on a new USB link (bus reset / re-plug)");
    tbm_cmd(1); CHECK(tbm.on && tbm.link == 2, "on again on the new link");
    tbm_cmd(0);

    /* 6. a full refresh, encoded and decoded */
    for (i = 0; i < 240 * 240; i++) {
        uint32_t x = i % 240, y = i / 240;
        pic[i] = (uint16_t)(y < 40 ? 0x18E3 : (x / 12 + y / 9) % 5 == 0 ? 0xF800 + y : (x * y) % 97 < 4 ? (uint16_t)rand() : 0x0841 * (y / 30));
    }
    blit_logical(0, 0, 240, 240, pic);
    memset(view, 0, sizeof view); view_seq = -1; view_gaps = 0;
    tbm_cmd(2); n = pump(5000);
    CHECK(same(), "full refresh: viewer == screen (%u B)", n);
    CHECK(view_gaps == 0, "seq without gaps");
    printf("full refresh: %u wire bytes, %u rects\n", n, tbm.rects);
    /* 7. a small change: only its segments */
    for (i = 0; i < 20 * 10; i++) pic[i] = 0x07E0;
    blit_logical(100, 100, 20, 10, pic);
    n = pump(100);
    CHECK(same() && n > 0 && n < 400, "small change: %u B", n);
    /* the same pixels again: nothing sent */
    blit_logical(100, 100, 20, 10, pic); n = pump(100);
    CHECK(n == 0 && same(), "redraw of unchanged pixels sends nothing (%u B)", n);
    /* 8. fills */
    tbm_lcd_fill(0, 200, 240, 40, 0x001F); n = pump(100);
    CHECK(same() && n < 30, "full-width fill: one 0x52 (%u B)", n);
    tbm_lcd_fill(35, 10, 50, 20, 0xFFE0); n = pump(100);
    CHECK(same(), "partial fill + rects (%u B)", n);
    /* 9. ring full: rects wait, nothing lost */
    CHECK(TBM_WIRE_MAX <= 4096u, "the largest frame (%u B) fits usb.c's 4096-B ring", (unsigned)TBM_WIRE_MAX);
    ring_cap = 1200; k = tbm.waits;           /* just above the largest frame: rects must wait */
    for (i = 0; i < 240 * 240; i++) pic[i] = (uint16_t)(i * 2654435761u >> 16);
    blit_logical(0, 0, 240, 240, pic);
    n = pump(100000);
    CHECK(same() && tbm.waits > k, "ring 1200 B: waits %u, still exact (%u B)", tbm.waits - k, n);
    CHECK(view_gaps == 0, "seq without gaps through 256 wraps (%u frames)", tbm.frames);
    ring_cap = 4096;
    /* busy (suspended): nothing goes, stays on */
    busy = 1; blit_logical(0, 0, 10, 10, pic + 5000); k = wire_n; tbm_step(); CHECK(wire_n == k && tbm.on, "suspended: holds");
    busy = 0; pump(100); CHECK(same(), "resumed: exact");
    /* 10. a lost frame -> the viewer sees the gap -> 0x50/2 -> exact again */
    for (i = 0; i < 240; i++) pic[i] = 0xABCD;
    blit_logical(0, 50, 240, 1, pic);
    tbm_step(); applied = wire_n; { uint32_t lost = wire_n; ring_used = 0;
      tbm_lcd_fill(0, 60, 240, 2, 0x1234); view_gaps = 0;
      view_apply(wire + lost, wire_n - lost); applied = wire_n; }
    CHECK(view_gaps == 1 && !same(), "dropped rect: the viewer sees a seq gap");
    tbm_cmd(2); pump(5000); CHECK(same(), "0x50/2 after the gap: exact");

    /* 11. ota.c: M-UPGRADE handshake 0x11 still answers the identity; 0x50 reaches the mirror */
    tbm_cmd(0); host_reset(); ctl_n = 0;
    host_frame(0x11, NULL, 0); ota_service(); split(ctl, ctl_n);
    CHECK(dl[0] == 34 && dec[0][2] == 0x11 && dec[0][3] == 27 && !memcmp(dec[0] + 6, OTA_IDENTITY, sizeof OTA_IDENTITY) &&
          dec[0][6 + 26] == 0, "0x11 -> identity " OTA_IDENTITY);
    ctl_n = 0; body[0] = 2; host_frame(0x50, body, 1); ota_service(); split(ctl, ctl_n);
    CHECK(tbm.on && dl[0] == 11 && dec[0][2] == 0x50 && dec[0][7] == 1, "0x50/2 via ota_service: on + hello");
    ctl_n = 0; host_frame(0x30, body, 1); ota_service(); CHECK(ctl_n == 0 && tbm.on, "0x30 outside a session: ignored");
    ctl_n = 0; host_frame(0x11, NULL, 0); ota_service(); split(ctl, ctl_n);
    CHECK(dec[0][2] == 0x11, "0x11 still identity after the mirror is on");
    /* 12. in an update session (ota_read), 0x50 is ignored; 0x11 answered; the read completes */
    tbm_off(); host_reset(); ctl_n = 0;
    body[0] = 2; host_frame(0x50, body, 1);
    host_frame(0x11, NULL, 0);
    { uint8_t r[8 + 16]; r[0] = 0; ota_wr32(r + 1, 0x1000); r[5] = 16; r[6] = 0; r[7] = 0; for (i = 0; i < 16; i++) r[8 + i] = (uint8_t)(0xA0 + i);
      /* the 0x30 reply: [?, addr32, len24, data] at dec 6.. ; ota_read wants addr at 7, len at 11, data at 14 */
      { uint8_t b2[30]; b2[0] = 0; ota_wr32(b2 + 1, 0x1000); b2[5] = 16; b2[6] = 0; b2[7] = 0; memcpy(b2 + 8, r + 8, 16); host_frame(0x30, b2, 24); } }
    { uint8_t dst[16]; int rc = ota_read(0x1000, dst, 16);
      CHECK(rc == 0 && dst[0] == 0xA0 && dst[15] == 0xAF, "ota_read completes past a 0x50 frame");
      CHECK(!tbm.on, "0x50 during an update session: ignored (mirror stays off)"); }
    k = split(ctl, ctl_n); { uint32_t q, ids = 0, hellos = 0; for (q = 0; q < k; q++) { ids += dec[q][2] == 0x11; hellos += dec[q][2] == 0x50; }
      CHECK(ids == 1 && hellos == 0, "in session: identity answered, no mirror hello"); }

    printf("%d PASS, %d FAIL\n", passes, fails);
    return fails != 0;
}
