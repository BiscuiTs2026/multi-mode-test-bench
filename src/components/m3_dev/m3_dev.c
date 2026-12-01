/*
 * m3_dev.c - M3 sensing scheduler and status formatting.
 */
#include "m3_dev.h"

#include "encoder_dev.h"
#include "pm_cmd.h"
#include "sonar_dev.h"
#include "track_dev.h"

#define M3_PING_MS      500u
#define M3_RETRY_MS     50u
#define M3_REPLY_MAX    96u

static uint8_t  s_active;
static uint32_t s_next_ping_ms;
static char     s_reply[M3_REPLY_MAX];

static char *put_s(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

static char *put_s_cap(char *p, const char *s, char *end)
{
    while ((*s != '\0') && (p + 1 < end)) {
        *p++ = *s++;
    }
    return p;
}

static char *put_i32_cap(char *p, int32_t v, char *end)
{
    char  b[11];
    char *q = &b[sizeof(b) - 1u];

    *q = '\0';
    if (v < 0) {
        if (p + 1 < end) {
            *p++ = '-';
        }
        v = -v;
    }
    do {
        *--q = (char)('0' + (v % 10));
        v /= 10;
    } while (v != 0);
    return put_s_cap(p, q, end);
}

static char *put_i32(char *p, int32_t v)
{
    if (v < 0) {
        *p++ = '-';
        return pm_cmd_sput_u32(p, (uint32_t)(-v));
    }
    return pm_cmd_sput_u32(p, (uint32_t)v);
}

void m3_dev_init(void)
{
    s_active       = 0u;
    s_next_ping_ms = 0u;
}

void m3_dev_enter(void)
{
    s_active       = 1u;
    s_next_ping_ms = 0u;
}

void m3_dev_exit(void)
{
    s_active = 0u;
}

void m3_dev_tick(uint32_t now_ms)
{
    if (s_active == 0u) {
        return;
    }
    if ((int32_t)(now_ms - s_next_ping_ms) < 0) {
        return;
    }
    if (sonar_dev_request_silent() == 0) {
        s_next_ping_ms = now_ms + M3_PING_MS;
    } else {
        s_next_ping_ms = now_ms + M3_RETRY_MS;
    }
}

int m3_dev_active(void)
{
    return (s_active != 0u) ? 1 : 0;
}

int m3_dev_distance(int32_t *cm10)
{
    return sonar_dev_last_distance(cm10);
}

void m3_dev_status(char *buf, size_t cap)
{
    int32_t cm10 = 0;
    int32_t enc;
    int     trk;
    char   *end;
    char   *p;

    if ((buf == NULL) || (cap == 0u)) {
        return;
    }
    end = buf + cap;
    p = put_s_cap(buf, "M3 D=", end);
    if (m3_dev_distance(&cm10) != 0) {
        p = pm_cmd_sput_f1(p, cm10);
    } else {
        p = put_s_cap(p, "---.-", end);
    }
    trk = track_dev_raw();
    p = put_s_cap(p, " T=", end);
    p = (trk >= 0) ? put_i32_cap(p, (int32_t)trk, end)
                   : put_s_cap(p, "-", end);
    enc = encoder_dev_count();
    p = put_s_cap(p, " E=", end);
    p = put_i32_cap(p, enc, end);
    *p = '\0';
}

static const char *detail(void)
{
    int32_t cm10 = 0;
    int32_t enc = encoder_dev_count();
    int     trk = track_dev_raw();
    char   *p = s_reply;

    p = put_s(p, "M3 stat dist=");
    if (m3_dev_distance(&cm10) != 0) {
        p = put_i32(p, cm10);
    } else {
        p = put_i32(p, -1);
    }
    p = put_s(p, " trk=");
    p = put_i32(p, (int32_t)trk);
    p = put_s(p, " enc=");
    p = put_i32(p, enc);
    p = put_s(p, "\r\n");
    *p = '\0';
    return s_reply;
}

const char *m3_dev_cmd(const char *line)
{
    const char *rest = NULL;

    if (pm_cmd_ci_equal(line, "M3") != 0) {
        return detail();
    }
    if (pm_cmd_ci_starts(line, "M3 ", &rest) == 0) {
        return NULL;
    }
    while (*rest == ' ') {
        rest++;
    }
    if (pm_cmd_ci_equal(rest, "STAT") != 0) {
        return detail();
    }
    return "M3 err=usage\r\n";
}
