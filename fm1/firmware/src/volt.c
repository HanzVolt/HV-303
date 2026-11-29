/* SPDX-License-Identifier: GPL-3.0-only */
/* TB-303 circuit-model firmware (ORIGINAL / DEVILFISH) for the FM-1 / SMK-37 measurement platform.
 * The only application translation unit the link compiles (tools/build.py). Platform first (platform.c, unchanged
 * from the P-Vox release it was copied from), then the TB-303 model, sequencer and UI (tb303_app.c).
 * Not combined: each board is its own image (build.sh: FM-1; build.sh --board smk37 --model elite: SMK-37 Elite). */
#define APP_NAME "HV-303"                   /* v1.6: the crash / USB rescue screens say HV-303 */
#define STORE_MAGIC 0x33303354u                 /* "T303": the store is this firmware's own (blob 2 only) */
#include <stdint.h>
/* v1.4: the MIDI clock receivers (usb.c, midi_uart.c, TIMER5) hand clock / Start / Continue / Stop / SPP to
 * tb303_clock.c with a time stamp; core 1 is started at power-on for the drum lane (tb303_app.c tb_core2_boot) */
static void tbc_rx(uint32_t st, uint32_t v);
#define APP_CLOCK_RX tbc_rx
#ifndef DINGHY_HOST
static void tb_core2_boot(void);
#define APP_CORE2_BOOT tb_core2_boot
#endif
#include "platform.c"
#include "tb303_app.c"
