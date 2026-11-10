#ifndef KEYPAD_H
#define KEYPAD_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

void Keypad_Init(void);
void Keypad_Task(uint32_t now);

#endif // KEYPAD_H