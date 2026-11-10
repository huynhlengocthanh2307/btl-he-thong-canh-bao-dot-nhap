#include "buzzer_led.h"

void Buzzer_Led_Init(void) {
    Buzzer_Set(0);
    Led_Show(0, 0, 0);
}

void Buzzer_Set(uint8_t state) {
    HAL_GPIO_WritePin(BUZZ_CTRL_PORT, BUZZ_CTRL_PIN, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Led_Show(uint8_t red, uint8_t green, uint8_t yellow) {
    HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, red ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_GRN_PORT, LED_GRN_PIN, green ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_YEL_PORT, LED_YEL_PIN, yellow ? GPIO_PIN_SET : GPIO_PIN_RESET);
}