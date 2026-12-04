#!/usr/bin/env python3
# v2.2 robot film (tools/robot_film.sh), from the radio-vis study: a SCRATCH copy of tests/host.c with the SPI bus modelled (12 MHz, 16 bit a pixel, the strip's paint time first), pixels landing when the DMA ends, film frames piped to ffmpeg
import sys
p = sys.argv[1]
s = open(p).read()
old_fill = s[s.index('static void lcd_fill('):s.index('#ifndef CV_MAX')]
new = r'''
/* RV: the SPI bus as the device has it. A write starts when the bus is free and the strip is painted (RV_PAINT_US), takes w*h*16 bits at 12 MHz; the pixels
 * show when it ends. host_spi_free_us is when the next write may start (the app reads it). */
static uint32_t host_spi_free_us, host_spi_busy_us, host_spi_n, host_spi_px; static uint32_t host_paint_us = 1500;
typedef struct { uint32_t end_us, x, y, w, h; uint16_t c; uint16_t *px; } host_dma_t;
static host_dma_t host_dq[256]; static uint32_t host_dq_w, host_dq_r;
static uint32_t host_dma_queue(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint16_t c)
{
    uint32_t now_us = fm1_ms * 1000u, start = now_us > host_spi_free_us ? now_us : host_spi_free_us, dur = (w * h * 16u + 11u) / 12u + 40u;
    host_dma_t *d = &host_dq[host_dq_w++ & 255u];
    d->end_us = start + dur; d->x = x; d->y = y; d->w = w; d->h = h; d->c = c;
    d->px = 0;
    if (px) { d->px = malloc(w * h * 2u); memcpy(d->px, px, w * h * 2u); }
    host_spi_free_us = d->end_us; host_spi_busy_us += dur; host_spi_n++; host_spi_px += w * h;
    return d->end_us;
}
static void host_dma_apply(void)
{
    while (host_dq_r != host_dq_w && host_dq[host_dq_r & 255u].end_us <= fm1_ms * 1000u) {
        host_dma_t *d = &host_dq[host_dq_r++ & 255u];
        uint32_t i, j;
        for (j = 0; j < d->h; j++) for (i = 0; i < d->w; i++) if (d->x + i < 240u && d->y + j < 240u) {
            uint16_t c = d->px ? d->px[j * d->w + i] : d->c;
            fb[(d->y + j) * 240u + d->x + i] = d->px ? (uint16_t)(c >> 8 | c << 8) : c;
        }
        free(d->px);
    }
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    tbm_lcd_fill(x, y, w, h, c);
    host_dma_queue(x, y, w, h, 0, c);
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    tbm_lcd_blit(x, y, w, h, px);
    host_dma_queue(x, y, w, h, px, 0);
}
'''
s = s.replace(old_fill, new)
# film frames to a pipe
s = s.replace('            write_ppm_as(name);\n            if (!log)', '''            if (getenv("RV_PIPE")) {
                static FILE *pipe_f; uint32_t i; static uint8_t rgb[240 * 240 * 3];
                if (!pipe_f) { char cmd[600]; snprintf(cmd, sizeof cmd, "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 240x240 -r %u -i - -c:v ffv1 %s", frame_fps, getenv("RV_PIPE")); pipe_f = popen(cmd, "w"); }
                for (i = 0; i < 240u * 240u; i++) { uint16_t c = fb[i]; rgb[i * 3] = (uint8_t)((c >> 11) * 255 / 31); rgb[i * 3 + 1] = (uint8_t)((c >> 5 & 63) * 255 / 63); rgb[i * 3 + 2] = (uint8_t)((c & 31) * 255 / 31); }
                fwrite(rgb, 1, sizeof rgb, pipe_f);
                atexit_pipe = pipe_f;
            } else write_ppm_as(name);
            if (!log)''', 1)
s = s.replace('static const char *host_out = "build/host/volt";', 'static const char *host_out = "build/host/volt"; static FILE *atexit_pipe;', 1)
s = s.replace('    fm1_ms++;\n', '    fm1_ms++;\n    host_dma_apply();\n', 1) if '    fm1_ms++;\n' in s else s
s = s.replace('    if (fm1_ms >= end_ms) {\n        write_wav();', '    if (fm1_ms >= end_ms) {\n        if (atexit_pipe) pclose(atexit_pipe);\n        fprintf(stderr, "SPI: %u strips, %u px, busy %u ms of %u ms (%.1f %%)\\n", host_spi_n, host_spi_px, host_spi_busy_us / 1000u, fm1_ms, host_spi_busy_us / 10.0 / fm1_ms);\n        write_wav();', 1)
s = s.replace('    perf_open();\n    host_store_io(0);', '    if (getenv("RV_PAINT_US")) host_paint_us = (uint32_t)atoi(getenv("RV_PAINT_US"));\n    perf_open();\n    host_store_io(0);', 1)
s = s.replace('#ifndef CV_MAX', '/* robot: the device waits in lcd_blit (lcd_sync) until the bus is free; the audio ISR runs on */\n#define RB_HOST_SPI_WAIT() do { while (fm1_ms * 1000u < host_spi_free_us) platform_poll(); } while (0)\nstatic void platform_poll(void);\n#ifndef CV_MAX', 1)
assert 'RB_HOST_SPI_WAIT' in s and 'host_dma_apply();' in s and 'atexit_pipe = pipe_f' in s and 'RV_PAINT_US' in s and 'busy %u ms' in s
open(p, 'w').write(s)
