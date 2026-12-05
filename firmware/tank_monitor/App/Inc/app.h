#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "event_groups.h"
#include "events.h"

// Shared RTOS objects
extern QueueHandle_t      g_event_queue;    /* Input    -> Analyzer */
extern QueueHandle_t      g_record_queue;   /* Analyzer -> Reporter */
extern EventGroupHandle_t g_health;         /* every task -> Supervisor */

// Diagnostics 
extern volatile uint32_t  g_event_drops;    /* written by Input only    */
extern volatile uint32_t  g_record_drops;   /* written by Analyzer only */
extern const char        *g_reset_cause;    /* set once before the scheduler runs */

#define HEALTH_INPUT       (1u << 0)
#define HEALTH_ANALYZER    (1u << 1)
#define HEALTH_REPORTER    (1u << 2)
#define HEALTH_ALL         (HEALTH_INPUT | HEALTH_ANALYZER | HEALTH_REPORTER)

void     app_init(void);       /* call once from MX_FREERTOS_Init() */
uint32_t app_now_ms(void);

void input_task(void *arg);
void analyzer_task(void *arg);
void reporter_task(void *arg);
void supervisor_task(void *arg);

#endif