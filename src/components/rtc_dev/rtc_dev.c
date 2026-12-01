/*
 * rtc_dev.c - the smallest useful calendar loop on this board:
 *   LSE-backed RTC seconds  ->  y/m/d h:m:s reply
 *   backup registers        ->  boot counter + one 32-bit parameter
 * No register access here; everything goes through pm_rtc_* / pm_bkp_*.
 */
#include "rtc_dev.h"

#include "pm_bkp.h"
#include "pm_cmd.h"
#include "pm_osal.h"
#include "pm_rtc.h"
#include "pm_time.h"

#define RTC_REPLY_MAX 192u

#define BKP_DR_MAGIC     0u
#define BKP_DR_LAYOUT    1u
#define BKP_DR_BOOT      2u
#define BKP_DR_PARAM_LO  3u
#define BKP_DR_PARAM_HI  4u
#define BKP_DR_COUNT     10u

#define RTC_BKP_MAGIC    0xA5C3u
#define RTC_BKP_LAYOUT   2u

static pm_rtc_t  s_rtc;
static pm_bkp_t  s_bkp;
static uint8_t   s_rtc_ready;
static uint8_t   s_bkp_ready;
static uint8_t   s_bkp_fresh;
static uint16_t  s_boot;
static uint32_t  s_param;
static char      s_reply[RTC_REPLY_MAX];

static char *put_s(char *p, const char *s)
{
    while (*s != '\0') {
        *p++ = *s++;
    }
    return p;
}

static uint32_t fallback_epoch(void)
{
    pm_datetime_t dt;
    uint32_t epoch = 0u;

    dt.year = 2026u;
    dt.month = 1u;
    dt.day = 1u;
    dt.hour = 0u;
    dt.minute = 0u;
    dt.second = 0u;
    dt.weekday = 0u;
    (void)pm_time_to_epoch(&dt, &epoch);
    return (epoch == 0u) ? 1u : epoch;
}

static void backup_load_or_init(void)
{
    pm_bkp_cfg_t cfg;
    uint16_t magic = 0u;
    uint16_t layout = 0u;
    uint16_t boot = 0u;
    uint16_t lo = 0u;
    uint16_t hi = 0u;

    cfg.hw_id = 0u;
    cfg.count = BKP_DR_COUNT;
    if (pm_bkp_init(&s_bkp, &cfg) != PM_OK) {
        return;
    }
    s_bkp_ready = 1u;

    (void)pm_bkp_read(&s_bkp, BKP_DR_MAGIC, &magic);
    (void)pm_bkp_read(&s_bkp, BKP_DR_LAYOUT, &layout);
    if ((magic == RTC_BKP_MAGIC) && (layout == RTC_BKP_LAYOUT)) {
        (void)pm_bkp_read(&s_bkp, BKP_DR_BOOT, &boot);
        (void)pm_bkp_read(&s_bkp, BKP_DR_PARAM_LO, &lo);
        (void)pm_bkp_read(&s_bkp, BKP_DR_PARAM_HI, &hi);
        s_param = ((uint32_t)hi << 16) | (uint32_t)lo;
    } else {
        (void)pm_bkp_write(&s_bkp, BKP_DR_MAGIC, RTC_BKP_MAGIC);
        (void)pm_bkp_write(&s_bkp, BKP_DR_LAYOUT, RTC_BKP_LAYOUT);
        (void)pm_bkp_write(&s_bkp, BKP_DR_BOOT, 0u);
        (void)pm_bkp_write(&s_bkp, BKP_DR_PARAM_LO, 0u);
        (void)pm_bkp_write(&s_bkp, BKP_DR_PARAM_HI, 0u);
        boot = 0u;
        s_param = 0u;
        s_bkp_fresh = 1u;
    }

    s_boot = (uint16_t)(boot + 1u);
    (void)pm_bkp_write(&s_bkp, BKP_DR_BOOT, s_boot);
}

void cal_dev_init(void)
{
    pm_rtc_cfg_t cfg;

    backup_load_or_init();

    cfg.hw_id = 0u;
    cfg.fallback_epoch = fallback_epoch();
    s_rtc_ready = (pm_rtc_init(&s_rtc, &cfg) == PM_OK) ? 1u : 0u;
    /* The RTCEN bit can survive a reset while the counter still holds power-on
     * garbage. A fresh BKP layout is the authority: seed the counter once. */
    if ((s_rtc_ready != 0u) && (s_bkp_fresh != 0u)) {
        (void)pm_rtc_set(&s_rtc, cfg.fallback_epoch);
    }
}

uint32_t cal_dev_epoch(void)
{
    uint32_t epoch = 0u;

    if ((s_rtc_ready == 0u) || (pm_rtc_now(&s_rtc, &epoch) != PM_OK)) {
        return 0u;
    }
    return epoch;
}

int cal_dev_ready(void)
{
    return (int)s_rtc_ready;
}

int cal_dev_set_epoch(uint32_t epoch)
{
    if ((s_rtc_ready == 0u) || (epoch == 0u)) {
        return -1;
    }
    return (pm_rtc_set(&s_rtc, epoch) == PM_OK) ? 0 : -1;
}

uint16_t cal_dev_boot_count(void)
{
    return s_boot;
}

uint32_t cal_dev_param(void)
{
    return s_param;
}

static const char *reply_time(void)
{
    pm_datetime_t dt;
    uint32_t epoch;
    char *p = s_reply;

    p = put_s(p, "TIME ");
    if (s_rtc_ready == 0u) {
        p = put_s(p, "err=rtc\r\n");
        *p = '\0';
        return s_reply;
    }
    epoch = cal_dev_epoch();
    if (epoch == 0u) {
        p = put_s(p, "err=read\r\n");
        *p = '\0';
        return s_reply;
    }

    pm_time_from_epoch(epoch, &dt);
    p = put_s(p, "y=");   p = pm_cmd_sput_u32(p, dt.year);
    p = put_s(p, " mo="); p = pm_cmd_sput_u32(p, dt.month);
    p = put_s(p, " d=");  p = pm_cmd_sput_u32(p, dt.day);
    p = put_s(p, " h=");  p = pm_cmd_sput_u32(p, dt.hour);
    p = put_s(p, " mi="); p = pm_cmd_sput_u32(p, dt.minute);
    p = put_s(p, " s=");  p = pm_cmd_sput_u32(p, dt.second);
    p = put_s(p, " wd="); p = pm_cmd_sput_u32(p, dt.weekday);
    p = put_s(p, " epoch="); p = pm_cmd_sput_u32(p, epoch);
    p = put_s(p, " up_ms="); p = pm_cmd_sput_u32(p, pm_osal_now_ms());
    p = put_s(p, " boot="); p = pm_cmd_sput_u32(p, s_boot);
    p = put_s(p, "\r\n");
    *p = '\0';
    return s_reply;
}

static const char *reply_param(void)
{
    char *p = s_reply;

    if (s_bkp_ready == 0u) {
        return "PARAM err=bkp\r\n";
    }
    p = put_s(p, "PARAM ok=1 boot=");
    p = pm_cmd_sput_u32(p, s_boot);
    p = put_s(p, " param=");
    p = pm_cmd_sput_u32(p, s_param);
    p = put_s(p, "\r\n");
    *p = '\0';
    return s_reply;
}

const char *cal_dev_cmd(const char *line)
{
    const char *rest = NULL;
    uint32_t v = 0u;

    if (line == NULL) {
        return NULL;
    }

    if (pm_cmd_ci_equal(line, "TIME")) {
        return reply_time();
    }
    if (pm_cmd_ci_starts(line, "TIMESET ", &rest)) {
        if ((s_rtc_ready == 0u) || !pm_cmd_parse_u32(rest, &v) ||
            (v == 0u) || (pm_rtc_set(&s_rtc, v) != PM_OK)) {
            return "TIMESET err\r\n";
        }
        return "TIMESET ok\r\n";
    }
    if (pm_cmd_ci_equal(line, "PARAM")) {
        return reply_param();
    }
    if (pm_cmd_ci_starts(line, "PARAM SET ", &rest)) {
        if ((s_bkp_ready == 0u) || !pm_cmd_parse_u32(rest, &v)) {
            return "PARAM err\r\n";
        }
        if ((pm_bkp_write(&s_bkp, BKP_DR_PARAM_LO,
                          (uint16_t)(v & 0xFFFFu)) != PM_OK) ||
            (pm_bkp_write(&s_bkp, BKP_DR_PARAM_HI,
                          (uint16_t)(v >> 16)) != PM_OK)) {
            return "PARAM err\r\n";
        }
        s_param = v;
        return "PARAM ok\r\n";
    }
    return NULL;
}
