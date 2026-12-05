#include "app.h"
#include "main.h"
#include "usart.h"     /* huart2 */
#include "task.h"
#include "config.h"
#include "rules.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static uint32_t s_seq;  


#define STATUS_LED_PIN   GPIO_PIN_5
#define STATUS_LED_PORT  GPIOA

static void status_led_init(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    g.Pin   = STATUS_LED_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(STATUS_LED_PORT, &g);
    HAL_GPIO_WritePin(STATUS_LED_PORT, STATUS_LED_PIN, GPIO_PIN_RESET);
}


static void state_str(uint8_t mask, char out[5])
{
    for (unsigned i = 0; i < SIG_COUNT; i++) {
        out[i] = (mask & SIG_BIT(i)) ? SIG_LETTERS[i] : '-';
    }
    out[SIG_COUNT] = '\0';
}

//only function that touches uart
static void send_line(uint32_t tick_ms, const char *kind, const char *fmt, ...)
{
    char buf[APP_LINE_MAX];
    int n = snprintf(buf, sizeof buf, "%lu,%lu,%s,",
                     (unsigned long)s_seq++, (unsigned long)tick_ms, kind);
    if (n < 0 || (size_t)n >= sizeof buf) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    (void)vsnprintf(buf + n, sizeof buf - (size_t)n, fmt, ap);
    va_end(ap);

    size_t len = strlen(buf);
    if (len > sizeof buf - 3u) {         
        len = sizeof buf - 3u;
    }
    buf[len++] = '\r';
    buf[len++] = '\n';
    (void)HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)len, 100);
}

void reporter_task(void *arg)
{
    (void)arg;
    record_t r;
    char     st[5];
    uint8_t  mask          = 0;
    uint8_t  active_alerts = 0;
    uint32_t last_hb       = app_now_ms();
    uint32_t seen_ev_drops = 0, seen_rec_drops = 0;

    status_led_init();
    send_line(app_now_ms(), "BOOT", "reset=%s,build=%s", g_reset_cause, APP_VERSION);

    for (;;) {
        const BaseType_t got = xQueueReceive(g_record_queue, &r, pdMS_TO_TICKS(APP_REPORTER_WAIT_MS));
        xEventGroupSetBits(g_health, HEALTH_REPORTER);

        if (got == pdPASS) {
            mask = r.mask;
            state_str(r.mask, st);
            switch ((rec_kind_t)r.kind) {
            case REC_INIT:
                send_line(r.tick_ms, "INIT", "state=%s", st);
                break;
            case REC_EDGE:
                send_line(r.tick_ms, "EDGE", "sig=%c,level=%u,state=%s",
                          SIG_LETTERS[r.id], (unsigned)r.level, st);
                break;
            case REC_ALERT:
                active_alerts++;
                send_line(r.tick_ms, "ALERT", "rule=%s,evidence=%s,held_ms=%lu,state=%s",
                          rules_name((rule_id_t)r.id),
                          (r.evidence == EVIDENCE_OBSERVED) ? "OBSERVED" : "INFERRED",
                          (unsigned long)r.value, st);
                break;
            case REC_CLEAR:
                if (active_alerts > 0u) { active_alerts--; }
                send_line(r.tick_ms, "CLEAR", "rule=%s,held_ms=%lu,state=%s",
                          rules_name((rule_id_t)r.id), (unsigned long)r.value, st);
                break;
            case REC_RAW:
                send_line(r.tick_ms, "RAW", "state=%s,pins=0x%02X", st, (unsigned)r.value);
                break;
            }

            HAL_GPIO_WritePin(STATUS_LED_PORT, STATUS_LED_PIN,
                              (active_alerts > 0u) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }

        //Dropped messages are security 'relevant'
        const uint32_t evd = g_event_drops, recd = g_record_drops;
        if (evd != seen_ev_drops || recd != seen_rec_drops) {
            seen_ev_drops = evd;
            seen_rec_drops = recd;
            send_line(app_now_ms(), "DROP", "ev_drops=%lu,rec_drops=%lu",
                      (unsigned long)evd, (unsigned long)recd);
        }

        //heartbeat proves the monitor is alive
        const uint32_t now = app_now_ms();
        if ((uint32_t)(now - last_hb) >= APP_HEARTBEAT_MS) {
            last_hb = now;
            state_str(mask, st);
            send_line(now, "HB", "state=%s,ev_drops=%lu,rec_drops=%lu",
                      st, (unsigned long)evd, (unsigned long)recd);
        }
    }
}