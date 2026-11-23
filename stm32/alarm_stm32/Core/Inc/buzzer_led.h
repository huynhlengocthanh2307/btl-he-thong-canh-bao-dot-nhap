#ifndef BUZZER_LED_H
#define BUZZER_LED_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define BUZZ_CTRL_PORT    GPIOB
#define BUZZ_CTRL_PIN     GPIO_PIN_1

#define LED_RED_PORT      GPIOB
#define LED_RED_PIN       GPIO_PIN_8

#define LED_GRN_PORT      GPIOB
#define LED_GRN_PIN       GPIO_PIN_9

#define LED_YEL_PORT      GPIOB
#define LED_YEL_PIN       GPIO_PIN_10

void Buzzer_Led_Init(void);
void Buzzer_Set(uint8_t state);
void Led_Show(uint8_t red, uint8_t green, uint8_t yellow);

#endif // BUZZER_LED_H