/* SPDX-License-Identifier: GPL-3.0-only */
/* v2.2.11 power-cut flash simulation (host only): the board's real ota.c (app side, step 1) and ldr_core.c (loader, step 2)
 * compiled against a simulated 1 MiB NOR flash and a host that serves the package's logical image. */
#ifndef FLASH_SIM_H
#define FLASH_SIM_H
#include <stdint.h>
#include <setjmp.h>
#define SIM_FLASH 0x100000u
extern uint8_t sim_flash[SIM_FLASH];
extern const uint8_t *sim_img; extern uint32_t sim_img_n;      /* the logical image the host serves */
extern long sim_ops, sim_cut_at; extern int sim_cut_mode;      /* flash operations so far; the one that loses power (-1 none); 0 before it, 1 torn */
extern jmp_buf sim_power;
extern uint32_t sim_clock;
extern int sim_range_bad;
int sim_erase(uint32_t off);
int sim_prog(uint32_t off, const void *p, uint32_t n);
int sim_fread(uint32_t off, void *p, uint32_t n);
int sim_wire(const uint8_t *p, uint32_t n);                    /* a device message to the host */
int sim_frame(const uint8_t **p, uint32_t *n);                 /* the host's reply (7-bit bytes) */
void sim_frame_done(void);
/* app.c / ldr.c */
int sim_app_session(void); int sim_app_cleanup(void); int sim_ldr_session(void);
extern int sim_committed;
#endif
