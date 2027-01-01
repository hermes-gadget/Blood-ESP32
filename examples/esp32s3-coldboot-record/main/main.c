// Cold-boot record shim (platform code only; the arithmetic is Blood in main.blood).
//
// NVS record written *after* both Blood calls return:
//   magic, seq, reset_reason, sum_n, sum, fact_n, fact, complete, crc32
// Every boot prints the previous record (validated: magic, complete marker and CRC) and then
// writes and reads back its own. A POWERON boot therefore leaves a record that a later attach
// can print.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "nvs.h"

extern int blood_cb_sum(int n);
extern int blood_cb_fact(int n);

#define REC_MAGIC 0x424C4F44u   /* "BLOD" */
#define REC_COMPLETE 0x600D0001u

typedef struct {
    uint32_t magic;
    uint32_t seq;
    uint32_t reset_reason;
    int32_t sum_n;
    int32_t sum;
    int32_t fact_n;
    int32_t fact;
    uint32_t complete;
    uint32_t crc;
} bootrec_t;

#define LOG_SLOTS 4
typedef struct {
    uint32_t magic;
    uint32_t count;               /* valid slots, oldest first */
    bootrec_t rec[LOG_SLOTS];
    uint32_t crc;                 /* crc32 over the fields above */
} bootlog_t;

static uint32_t crc32_of(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static int rec_valid(const bootrec_t *r)
{
    if (r->magic != REC_MAGIC || r->complete != REC_COMPLETE) return 0;
    return r->crc == crc32_of(r, offsetof(bootrec_t, crc));
}

static const char *rname(esp_reset_reason_t r)
{
    switch (r) {
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_EXT: return "EXT";
    case ESP_RST_SW: return "SW";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT_WDT";
    case ESP_RST_TASK_WDT: return "TASK_WDT";
    case ESP_RST_WDT: return "WDT";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_SDIO: return "SDIO";
    case ESP_RST_USB: return "USB";
    case ESP_RST_JTAG: return "JTAG";
    default: return "UNKNOWN";
    }
}

void app_main(void)
{
    esp_reset_reason_t cur = esp_reset_reason();

    printf("this boot reset reason: %d (%s)\n", (int)cur, rname(cur));

    nvs_handle_t h;
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        e = nvs_flash_init();
    }
    if (e == ESP_OK) e = nvs_open("cboot", NVS_READWRITE, &h);
    if (e != ESP_OK) {
        printf("nvs open failed: %d\n", (int)e);
        return;
    }

    bootlog_t log;
    memset(&log, 0, sizeof log);
    size_t len = sizeof log;
    int have_log = 0;
    if (nvs_get_blob(h, "log", &log, &len) == ESP_OK && len == sizeof log &&
        log.magic == REC_MAGIC && log.count <= LOG_SLOTS &&
        log.crc == crc32_of(&log, offsetof(bootlog_t, crc))) {
        have_log = 1;
        printf("record log (%lu slot(s)):\n", (unsigned long)log.count);
        for (uint32_t i = 0; i < log.count; i++) {
            const bootrec_t *r = &log.rec[i];
            printf("  log[%lu]: seq=%lu reset=%d (%s) sum(%d)=%d fact(%d)=%d complete=0x%08x crc=%s\n",
                   (unsigned long)i, (unsigned long)r->seq, (int)r->reset_reason,
                   rname((esp_reset_reason_t)r->reset_reason), (int)r->sum_n, (int)r->sum,
                   (int)r->fact_n, (int)r->fact, (unsigned)r->complete,
                   rec_valid(r) ? "ok" : "BAD");
        }
        if (log.count == 0) printf("  (empty)\n");
    } else {
        /* Missing or malformed: never index the stale buffer below. */
        memset(&log, 0, sizeof log);
        printf("record log: none recorded\n");
    }
    fflush(stdout);

    volatile int n1 = 100;
    volatile int n2 = 10;
    int s1 = blood_cb_sum(n1);
    int f1 = blood_cb_fact(n2);
    printf("blood_cb_sum(%d) = %d\n", (int)n1, s1);
    printf("blood_cb_fact(%d) = %d\n", (int)n2, f1);
    fflush(stdout);

    bootrec_t now;
    memset(&now, 0, sizeof now);
    now.magic = REC_MAGIC;
    now.seq = have_log && log.count > 0 ? log.rec[log.count - 1].seq + 1u : 1u;
    now.reset_reason = (uint32_t)cur;
    now.sum_n = (int32_t)n1;
    now.sum = (int32_t)s1;
    now.fact_n = (int32_t)n2;
    now.fact = (int32_t)f1;
    now.complete = REC_COMPLETE;
    now.crc = crc32_of(&now, offsetof(bootrec_t, crc));

    if (have_log && log.count == LOG_SLOTS) {
        memmove(&log.rec[0], &log.rec[1], sizeof(bootrec_t) * (LOG_SLOTS - 1));
        log.count = LOG_SLOTS - 1;
    }
    log.magic = REC_MAGIC;
    log.rec[log.count] = now;
    log.count++;
    log.crc = crc32_of(&log, offsetof(bootlog_t, crc));

    e = nvs_set_blob(h, "log", &log, sizeof log);
    if (e == ESP_OK) e = nvs_commit(h);
    bootlog_t back;
    memset(&back, 0, sizeof back);
    size_t blen = sizeof back;
    esp_err_t r = (e == ESP_OK) ? nvs_get_blob(h, "log", &back, &blen) : e;
    int ok = (e == ESP_OK) && (r == ESP_OK) && (blen == sizeof back) &&
             (memcmp(&back, &log, sizeof log) == 0) &&
             (back.crc == crc32_of(&back, offsetof(bootlog_t, crc)));
    printf("record: appended seq=%lu reset=%s complete=0x%08x written=%s readback=%s\n",
           (unsigned long)now.seq, rname(cur), (unsigned)now.complete,
           (e == ESP_OK) ? "ok" : "err",
           (r == ESP_OK) ? (ok ? "ok" : "mismatch") : "err");
    fflush(stdout);
    nvs_close(h);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
