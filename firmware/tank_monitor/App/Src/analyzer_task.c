#include "app.h"
#include "task.h"
#include "config.h"
#include "rules.h"

static void post_record(const record_t *r)
{
    if (xQueueSend(g_record_queue, r, 0) != pdPASS) {
        g_record_drops++;
    }
}

void analyzer_task(void *arg)
{
    (void)arg;
    rules_t rules;
    rules_init(&rules);

    for (;;) {
        /* Wake on an event or after APP_ANALYZER_WAIT_MS */
        event_t e;
        const BaseType_t got = xQueueReceive(g_event_queue, &e, pdMS_TO_TICKS(APP_ANALYZER_WAIT_MS));
        xEventGroupSetBits(g_health, HEALTH_ANALYZER);

        if (got == pdPASS) {
            record_t rec = { .tick_ms = e.tick_ms };
            switch ((event_type_t)e.type) {
            case EVT_INIT:
                rules_arm(&rules, e.mask, e.tick_ms);
                rec.kind = REC_INIT;
                rec.mask = rules.mask;
                post_record(&rec);
                break;
            case EVT_EDGE:
                rules_apply_edge(&rules, (signal_id_t)e.sig, e.level != 0u, e.tick_ms);
                rec.kind  = REC_EDGE;
                rec.id    = e.sig;
                rec.level = e.level;
                rec.mask  = rules.mask;
                post_record(&rec);
                break;
            case EVT_RAW:
                rec.kind  = REC_RAW;
                rec.mask  = e.mask;
                rec.value = e.pins;
                post_record(&rec);
                break;
            }
        }

        //Evaluate after every wakeup
        const uint32_t now = app_now_ms();
        rule_event_t out[RULE_COUNT];
        const size_t n = rules_evaluate(&rules, now, out, RULE_COUNT);
        for (size_t i = 0; i < n; i++) {
            record_t a = {
                .tick_ms  = now,
                .value    = out[i].held_ms,
                .kind     = (out[i].action == RULE_ACT_RAISE) ? REC_ALERT : REC_CLEAR,
                .id       = out[i].rule,
                .evidence = (uint8_t)rules_evidence((rule_id_t)out[i].rule),
                .mask     = rules.mask,
            };
            post_record(&a);
        }
    }
}