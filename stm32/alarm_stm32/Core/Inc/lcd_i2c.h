#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* Dia chi I2C cua module LCD (da dich 1 bit). Module PCF8574 thuong la 0x27,
 * module PCF8574A thuong la 0x3F. Neu LCD khong len chu, thu doi 0x27 -> 0x3F. */
#define LCD_I2C_ADDR    (0x27 << 1)
#define LCD_COLS        16

/*
 * [SUA 24/11/2026] LOI 3: truoc day khai bao Lcd_Init(I2C_HandleTypeDef *hi2c),
 *   nhung module_api.h / app_run.c goi Lcd_Init() KHONG tham so => tham so nhan
 *   gia tri rac, LCD khong khoi tao dung.
 *   CACH SUA: doi thanh Lcd_Init(void); ben trong lcd_i2c.c dung truc tiep hi2c1
 *   (extern I2C_HandleTypeDef hi2c1; do CubeMX sinh trong main.c).
 */
void Lcd_Init(void);
void Lcd_Clear(void);
void Lcd_SetCursor(uint8_t row, uint8_t col);
void Lcd_Print(uint8_t row, const char *str);

#endif // LCD_I2C_H
