/*
 * mode_dev.h - mode layer skeleton.
 *
 * Every mode implements OnEnter / Tick / OnExit (plus OnEvent). All input
 * that a mode can see is funnelled through one entry, mode_dev_post(), and
 * the main loop drains the queue from mode_dev_tick(). The scheduler is
 * deliberately tiny: a fixed queue and five built-in modes
 * (IDLE, M1 environment, M2 actuators, M3 sensing, M4 calendar).
 */
#ifndef MODE_DEV_H
#define MODE_DEV_H

#include "pm_common.h"

typedef struct mode_dev mode_dev_t;

typedef enum {
    MODE_EVT_NONE = 0,
    MODE_EVT_KEY = 1,   /* arg = MODE_KEY_ARG(id, pressed) */
    MODE_EVT_CMD = 2,   /* arg = MODE_CMD_ARG(cmd_id, value) */
    MODE_EVT_ENC = 3,   /* arg = signed detent delta, cast to uint32_t */
    MODE_EVT_ENC_BTN = 4, /* arg = 1 on press, 0 on release */
    MODE_EVT_USER = 16  /* application-defined events start here */
} mode_evt_id_t;

/* Command ids carried by MODE_EVT_CMD. */
#define MODE_CMD_SET  1u
#define MODE_CMD_GET  2u
#define MODE_CMD_MODE 3u

#define MODE_KEY_ARG(id, pressed) \
    (((uint32_t)(id) & 0xFFu) | ((pressed) ? 0x100u : 0u))
#define MODE_CMD_ARG(id, value) \
    (((uint32_t)(id) & 0xFFu) | ((uint32_t)(value) << 8))

typedef struct {
    mode_evt_id_t id;
    uint32_t      arg;
} mode_evt_t;

typedef struct {
    const char *name;
    void (*on_enter)(mode_dev_t *m, uint32_t now_ms);
    void (*on_event)(mode_dev_t *m, const mode_evt_t *e, uint32_t now_ms);
    void (*tick)(mode_dev_t *m, uint32_t now_ms);
    void (*on_exit)(mode_dev_t *m, uint32_t now_ms);
} mode_ops_t;

/* Registers the built-in mode table, enters mode 0 and arms telemetry.
 * `epoch_fn` may be NULL; when present the frame carries the RTC epoch. */
void mode_dev_init(uint32_t (*epoch_fn)(void));

/* Unified event entry. Main-loop context only (the queue is not ISR-safe):
 * accepted -> 0, queue full -> -1, not initialised -> -2. */
int mode_dev_post(mode_evt_id_t id, uint32_t arg);

/* Drains the event queue, runs the current mode's tick and emits a telemetry
 * frame every 1000 ms. */
void mode_dev_tick(uint32_t now_ms);

/* MODE [n] / SET <tel|thr|temp|rh|ntc|pot|mode> <v> /
 * GET [tel|thr|temp|rh|ntc|pot|mode|sel|alm|out|up] / TEL /
 * EVENT <id> [arg]. NULL when the line is not ours. */
const char *mode_dev_cmd(const char *line);

uint8_t     mode_dev_current(void);
const char *mode_dev_current_name(void);
uint32_t    mode_dev_event_count(void);

/* IDLE-only 500 ms counter shown on OLED row 4 and mirrored by PA12. */
uint32_t    mode_dev_idle_heartbeat(void);

#endif /* MODE_DEV_H */
