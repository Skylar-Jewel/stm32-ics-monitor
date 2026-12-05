#include "app.h"
#include "main.h"
#include "iwdg.h"  
#include "task.h"
#include "config.h"


void supervisor_task(void *arg)
{
    (void)arg;
    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(APP_SUPERVISOR_PERIOD_MS));

        //returns bits as they were before clearing
        const EventBits_t seen = xEventGroupClearBits(g_health, HEALTH_ALL);
        if ((seen & HEALTH_ALL) == HEALTH_ALL) {
            HAL_IWDG_Refresh(&hiwdg);
        }
    }
}