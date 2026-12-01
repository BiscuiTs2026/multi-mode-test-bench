/*
 * pm_linebuf.c - see pm_linebuf.h. No hardware, no allocation, host-testable.
 */
#include "pm_linebuf.h"

#include <stddef.h>

static void linebuf_clear(pm_linebuf_t *lb)
{
    lb->len = 0u;
    lb->overflow = 0u;
    lb->emit = 0u;
}

static int linebuf_finish(pm_linebuf_t *lb, const char **line)
{
    lb->buf[lb->len] = '\0';
    lb->emit = 1u;
    if (line != NULL) {
        *line = lb->buf;
    }
    return (lb->overflow != 0u) ? 2 : 1;
}

void pm_linebuf_init(pm_linebuf_t *lb)
{
    if (lb == NULL) {
        return;
    }
    lb->buf[0] = '\0';
    lb->last_ms = 0u;
    linebuf_clear(lb);
}

const char *pm_linebuf_str(const pm_linebuf_t *lb)
{
    return (lb == NULL) ? "" : lb->buf;
}

int pm_linebuf_feed(pm_linebuf_t *lb, uint8_t byte, uint32_t now_ms,
                    const char **line)
{
    if (line != NULL) {
        *line = NULL;
    }
    if (lb == NULL) {
        return 0;
    }

    if ((byte == (uint8_t)'\r') || (byte == (uint8_t)'\n')) {
        /* Swallow the paired terminator after a line was already emitted. */
        if (lb->emit != 0u) {
            linebuf_clear(lb);
            return 0;
        }
        if ((lb->len == 0u) && (lb->overflow == 0u)) {
            return 0;
        }
        return linebuf_finish(lb, line);
    }

    /* First printable byte after an emitted line starts the next one. */
    if (lb->emit != 0u) {
        linebuf_clear(lb);
    }
    lb->last_ms = now_ms;

    if ((byte >= 0x20u) && (byte < 0x7Fu)) {
        if (lb->len < (PM_LINEBUF_MAX - 1u)) {
            lb->buf[lb->len] = (char)byte;
            lb->len++;
        } else {
            lb->overflow = 1u;    /* broken frame: keep counting, discard later */
        }
    }
    return 0;
}

int pm_linebuf_idle(pm_linebuf_t *lb, uint32_t now_ms, uint32_t idle_ms,
                    const char **line)
{
    if (line != NULL) {
        *line = NULL;
    }
    if (lb == NULL) {
        return 0;
    }
    if (lb->emit != 0u) {
        return 0;               /* the line was already handed to the caller */
    }
    if ((lb->len == 0u) && (lb->overflow == 0u)) {
        return 0;
    }
    if ((uint32_t)(now_ms - lb->last_ms) < idle_ms) {
        return 0;
    }
    return linebuf_finish(lb, line);
}
