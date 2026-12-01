/*
 * pm_linebuf.h - byte-fed command framing shared by every console port.
 *
 * One instance per UART. It turns an arbitrary byte stream into complete
 * ASCII lines and makes the three real-world cases explicit:
 *   half frame : the line is still growing when a read boundary is crossed
 *   sticky     : several lines arrive in one read (each CR/LF ends one)
 *   broken     : the line exceeds the buffer and is discarded, never executed
 * Control bytes other than CR/LF are ignored; only 0x20..0x7E is stored.
 */
#ifndef PM_LINEBUF_H
#define PM_LINEBUF_H

#include <stdint.h>

#define PM_LINEBUF_MAX 64u

typedef struct {
    char     buf[PM_LINEBUF_MAX];
    uint8_t  len;
    uint8_t  overflow;
    uint8_t  emit;       /* buf holds a line already handed to the caller */
    uint32_t last_ms;    /* last byte seen, for the idle flush */
} pm_linebuf_t;

void        pm_linebuf_init(pm_linebuf_t *lb);

/* Current line. Only valid right after pm_linebuf_feed()/idle returned 1 or 2. */
const char *pm_linebuf_str(const pm_linebuf_t *lb);

/* Feed one byte. Returns 0 = no line, 1 = a complete line (*line), 2 = the
 * line overflowed and was discarded (*line is the truncated prefix). */
int pm_linebuf_feed(pm_linebuf_t *lb, uint8_t byte, uint32_t now_ms,
                    const char **line);

/* Execute a partial line once it stops growing. Same return codes. */
int pm_linebuf_idle(pm_linebuf_t *lb, uint32_t now_ms, uint32_t idle_ms,
                    const char **line);

#endif /* PM_LINEBUF_H */
