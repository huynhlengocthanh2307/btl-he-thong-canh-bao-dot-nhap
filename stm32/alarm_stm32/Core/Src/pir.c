#include "pir.h"
#include "events.h"

static uint32_t pir_start_tick = 0;
static uint32_t pir_last_trigger_tick = 0;
static volatile uint8_t pir_exti_flag = 0;

void Pir_Init(void) {
    pir_start_tick = HAL_GetTick();
    pir_last_trigger_tick = 0;
    pir_exti_flag = 0;
}

void Pir_OnInterrupt(void) {
    pir_exti_flag = 1;
}

void Pir_Task(uint32_t now) {
    if (now - pir_start_tick < PIR_WARMUP_TIME_MS) {
        pir_exti_flag = 0;
        return;
    }

    if (pir_exti_flag) {
        pir_exti_flag = 0;
        if (now - pir_last_trigger_tick >= PIR_COOLDOWN_MS) {
            if (HAL_GPIO_ReadPin(PIR_PORT, PIR_PIN) == GPIO_PIN_SET) {
                pir_last_trigger_tick = now;
                Event_Post(EVENT_PIR, 0);
            }
        }
    }
}