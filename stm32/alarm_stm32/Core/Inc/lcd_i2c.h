#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

#define LCD_I2C_ADDR    (0x27 << 1)

void Lcd_Init(I2C_HandleTypeDef *hi2c);
void Lcd_Clear(void);
void Lcd_SetCursor(uint8_t row, uint8_t col);
void Lcd_Print(uint8_t row, const char *str);

#endif // LCD_I2C_H