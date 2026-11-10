#ifndef PIR_H
#define PIR_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define PIR_PORT             GPIOA
#define PIR_PIN              GPIO_PIN_4

#define PIR_WARMUP_TIME_MS   30000 
#define PIR_COOLDOWN_MS      2000  

void Pir_Init(void);
void Pir_Task(uint32_t now);
void Pir_OnInterrupt(void);

#endif // PIR_H