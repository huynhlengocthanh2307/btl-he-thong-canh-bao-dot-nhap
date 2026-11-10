#include "lcd_i2c.h"

static I2C_HandleTypeDef *lcd_hi2c = NULL;

static void Lcd_Write4Bits(uint8_t nibble, uint8_t rs) {
    uint8_t data = (nibble & 0xF0) | (rs ? 0x01 : 0x00) | 0x08;
    uint8_t pData[2];
    pData[0] = data | 0x04;
    pData[1] = data;
    HAL_I2C_Master_Transmit(lcd_hi2c, LCD_I2C_ADDR, pData, 2, 50);
}

static void Lcd_SendCmd(uint8_t cmd) {
    Lcd_Write4Bits(cmd & 0xF0, 0);
    Lcd_Write4Bits((cmd << 4) & 0xF0, 0);
}

static void Lcd_SendData(uint8_t data) {
    Lcd_Write4Bits(data & 0xF0, 1);
    Lcd_Write4Bits((data << 4) & 0xF0, 1);
}

void Lcd_Init(I2C_HandleTypeDef *hi2c) {
    lcd_hi2c = hi2c;
    HAL_Delay(50);
    Lcd_Write4Bits(0x30, 0);
    HAL_Delay(5);
    Lcd_Write4Bits(0x30, 0);
    HAL_Delay(1);
    Lcd_Write4Bits(0x30, 0);
    Lcd_Write4Bits(0x20, 0);

    Lcd_SendCmd(0x28);
    Lcd_SendCmd(0x0C);
    Lcd_SendCmd(0x06);
    Lcd_Clear();
}

void Lcd_Clear(void) {
    Lcd_SendCmd(0x01);
    HAL_Delay(2);
}

void Lcd_SetCursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0) ? (0x80 + col) : (0xC0 + col);
    Lcd_SendCmd(addr);
}

void Lcd_Print(uint8_t row, const char *str) {
    Lcd_SetCursor(row, 0);
    while (*str) {
        Lcd_SendData((uint8_t)(*str++));
    }
}