#include <stdbool.h>
#include "app.h"
#include "main.h"
#include "task.h"
#include "config.h"
#include "signal_map.h"


typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    GPIO_PinState active_level;   //means 'asserted'
    uint8_t       debounce_samples;
} sig_hw_t;

#define SAMPLES(ms)  ((uint8_t)((ms) / APP_SAMPLE_PERIOD_MS))

static const sig_hw_t HW[SIG_COUNT] = {
    [SIG_H] = { SIG_HIGH_FLOAT_GPIO_Port, SIG_HIGH_FLOAT_Pin, GPIO_PIN_SET,   SAMPLES(APP_DEBOUNCE_FLOAT_MS)    },
    [SIG_L] = { SIG_LOW_FLOAT_GPIO_Port,  SIG_LOW_FLOAT_Pin,  GPIO_PIN_RESET, SAMPLES(APP_DEBOUNCE_FLOAT_MS)    },
    [SIG_V] = { SIG_DRAIN_VALVE_GPIO_Port, SIG_DRAIN_VALVE_Pin, GPIO_PIN_RESET, SAMPLES(APP_DEBOUNCE_ACTUATOR_MS) },
    [SIG_P] = { SIG_PUMP_GPIO_Port,       SIG_PUMP_Pin,       GPIO_PIN_RESET, SAMPLES(APP_DEBOUNCE_ACTUATOR_MS) },
};

_Static_assert(APP_DEBOUNCE_FLOAT_MS    >= APP_SAMPLE_PERIOD_MS, "float debounce shorter than sample period");
_Static_assert(APP_DEBOUNCE_ACTUATOR_MS >= APP_SAMPLE_PERIOD_MS, "actuator debounce shorter than sample period");

static bool read_asserted(signal_id_t s)
{
    return HAL_GPIO_ReadPin(HW[s].port, HW[s].pin) == HW[s].active_level;
}

static void post_event(const event_t *e)
{
    //this task must not wait on anyone
    if (xQueueSend(g_event_queue, e, 0) != pdPASS) {
        g_event_drops++;
    }
}

void input_task(void *arg)
{
    (void)arg;
    bool    stable[SIG_COUNT];
    uint8_t count[SIG_COUNT] = {0};

    xEventGroupSetBits(g_health, HEALTH_INPUT);
    vTaskDelay(pdMS_TO_TICKS(APP_BOOT_SETTLE_MS));

    //Take the start state as the baseline (no alerts on the first read). */
    uint8_t mask = 0;
    for (unsigned s = 0; s < SIG_COUNT; s++) {
        stable[s] = read_asserted((signal_id_t)s);
        if (stable[s]) {
            mask |= (uint8_t)SIG_BIT(s);
        }
    }
    event_t init = { .tick_ms = app_now_ms(), .type = EVT_INIT, .mask = mask };
    post_event(&init);

    TickType_t wake = xTaskGetTickCount();
#if APP_CAPTURE_MODE
    unsigned raw_div = 0;
#endif

    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(APP_SAMPLE_PERIOD_MS));
        xEventGroupSetBits(g_health, HEALTH_INPUT);

#if APP_CAPTURE_MODE
        uint8_t raw_mask = 0, pins = 0;
#endif
        for (unsigned s = 0; s < SIG_COUNT; s++) {
            const bool raw = read_asserted((signal_id_t)s);
#if APP_CAPTURE_MODE
            if (raw) { raw_mask |= (uint8_t)SIG_BIT(s); }
            if (HAL_GPIO_ReadPin(HW[s].port, HW[s].pin) == GPIO_PIN_SET) { pins |= (uint8_t)SIG_BIT(s); }
#endif
            if (raw == stable[s]) {
                count[s] = 0; 
            } else if (++count[s] >= HW[s].debounce_samples) {
                stable[s] = raw;       
                count[s]  = 0;
                event_t e = { .tick_ms = app_now_ms(), .type = EVT_EDGE,
                              .sig = (uint8_t)s, .level = raw ? 1u : 0u };
                post_event(&e);
            }
        }

#if APP_CAPTURE_MODE
        if (++raw_div >= (100u / APP_SAMPLE_PERIOD_MS)) {   
            raw_div = 0;
            event_t r = { .tick_ms = app_now_ms(), .type = EVT_RAW, .mask = raw_mask, .pins = pins };
            post_event(&r);
        }
#endif
    }
}