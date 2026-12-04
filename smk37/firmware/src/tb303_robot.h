/* SPDX-License-Identifier: GPL-3.0-only */
/* HV-303 v2.2 robot DJ (on for the SMK-37 Elite; tb303_robot.c): the declarations the audio interrupt and ui_draw need before the module.
 * TB_ROBOT 0: none of it exists (default: on, both boards). Included by tb303_app.c after the RADIO snapshot (tbrv), inside #if TB_ROBOT. */
#ifndef TB303_ROBOT_H
#define TB303_ROBOT_H
#ifndef TB_ROBOT
#define TB_ROBOT 1
#endif
#if TB_ROBOT
static volatile uint8_t rb_c1_want;             /* main loop: strips are queued for the plate stage (core 1 may take them) */
static volatile uint8_t rb_c0_done;             /* audio ISR: core 0 has finished the 303 (core 1 stops at its next row) */
static volatile uint8_t rb_c1_work;             /* audio ISR: this block's drums / pad go with core 1's job (tbd_job first) */
static void rb_c1_job(uint32_t n);              /* core 1: tbd_job (when rb_c1_work), then the robot's plate rows until rb_c0_done */
#ifdef DINGHY_HOST
static void rb_c1_host(void);                   /* host: core 1's share, a few rows a block (RB_C1_ROWS) */
#endif
static int rb_draw(void);                       /* ui_draw: 1 = the robot has the screen this pass (LARGE not painted) */
#endif
#endif
