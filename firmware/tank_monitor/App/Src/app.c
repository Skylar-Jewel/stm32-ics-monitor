#include "app.h"
#include "main.h"      /* HAL, Error_Handler, RCC flags */
#include "task.h"

//Build time guardrails
#if !defined(configCHECK_FOR_STACK_OVERFLOW) || (configCHECK_FOR_STACK_OVERFLOW == 0)
#error "CubeMX: FreeRTOS > Config parameters > CHECK_FOR_STACK_OVERFLOW must be Option2"
#endif
#if !defined(configUSE_MALLOC_FAILED_HOOK) || (configUSE_MALLOC_FAILED_HOOK == 0)
#error "CubeMX: FreeRTOS > Config parameters > USE_MALLOC_FAILED_HOOK must be Enabled"
#endif
_Static_assert(configTOTAL_HEAP_SIZE >= 24576u,
               "CubeMX: FreeRTOS TOTAL_HEAP_SIZE too small for this app; use 32768");

QueueHandle_t      g_event_queue;
QueueHandle_t      g_record_queue;
EventGroupHandle_t g_health;
volatile uint32_t  g_event_drops;
volatile uint32_t  g_record_drops;
const char        *g_reset_cause = "UNKNOWN";

uint32_t app_now_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

//Has to run before reset flag clears
static const char *detect_reset_cause(void)
{
    const char *cause = "UNKNOWN";

    if      (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)) { cause = "IWDG";      }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST)) { cause = "WWDG";      }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST))  { cause = "SOFTWARE";  }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_LPWRRST)) { cause = "LOW_POWER"; }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST))  { cause = "POWER_ON";  }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_BORRST))  { cause = "BROWN_OUT"; }
    else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST))  { cause = "RESET_PIN"; }

    __HAL_RCC_CLEAR_RESET_FLAGS();
    return cause;
}

void app_init(void)
{
    g_reset_cause = detect_reset_cause();

    g_event_queue  = xQueueCreate(16, sizeof(event_t));
    g_record_queue = xQueueCreate(32, sizeof(record_t));
    g_health       = xEventGroupCreate();
    if (g_event_queue == NULL || g_record_queue == NULL || g_health == NULL) {
        Error_Handler();
    }

    //Stack sizes are in words and high number = higher priority
    BaseType_t ok = pdPASS;
    ok &= xTaskCreate(supervisor_task, "super",    256, NULL, 4, NULL);
    ok &= xTaskCreate(input_task,      "input",    256, NULL, 3, NULL);
    ok &= xTaskCreate(analyzer_task,   "analyzer", 256, NULL, 2, NULL);
    ok &= xTaskCreate(reporter_task,   "reporter", 512, NULL, 1, NULL);
    if (ok != pdPASS) {
        Error_Handler();
    }
}