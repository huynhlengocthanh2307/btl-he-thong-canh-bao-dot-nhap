/*
 * Driver LCD 1602 qua I2C (PCF8574), I2C1: PB6 = SCL, PB7 = SDA.
 *
 * [SUA 24/11/2026]
 *  LOI 3: Lcd_Init(I2C_HandleTypeDef*) lech chu ky so voi cho goi Lcd_Init().
 *    CACH SUA: Lcd_Init(void), ben trong gan lcd_hi2c = &hi2c1 (extern ben duoi).
 *  Phu: module_api.h noi "driver tu dem khoang trang" nhung Lcd_Print cu khong
 *    lam vay => chu cu con sot lai tren man hinh (vd "ENTER PASSWORD" de len "ARMED").
 *    CACH SUA: Lcd_Print gui du 16 ky tu, thieu thi dem bang dau cach.
 *  Phu: them kiem tra lcd_hi2c == NULL de khong bi HardFault neu chua khoi tao.
 *  [SUA dot 2] LCD bi rut/loi bus I2C: truoc day moi byte cho toi 50 ms nen mot
 *    lan Lcd_Print co the treo > 1 giay, ca he thong (ke ca bao dong) bi cham theo.
 *    CACH SUA: gap loi I2C thi bo qua moi lenh ghi LCD trong LCD_BACKOFF_MS roi thu lai.
 */
#include "lcd_i2c.h"

extern I2C_HandleTypeDef hi2c1;      /* [SUA] CubeMX sinh trong main.c */

#define LCD_BACKOFF_MS  2000u
static I2C_HandleTypeDef *lcd_hi2c = NULL;
static uint8_t  lcd_backoff = 0;       /* [SUA dot 2] 1 = dang tam bo qua LCD vi loi I2C */
static uint32_t lcd_backoff_until = 0;

static void Lcd_Write4Bits(uint8_t nibble, uint8_t rs) {
    uint8_t data = (nibble & 0xF0) | (rs ? 0x01 : 0x00) | 0x08;
    uint8_t pData[2];
    if (lcd_hi2c == NULL) return;    /* [SUA] chua Lcd_Init thi bo qua */
    if (lcd_backoff) {               /* [SUA dot 2] dang nghi sau loi: khong cham vao bus */
        if ((int32_t)(HAL_GetTick() - lcd_backoff_until) < 0) return;
        lcd_backoff = 0;
    }
    pData[0] = data | 0x04;
    pData[1] = data;
    if (HAL_I2C_Master_Transmit(lcd_hi2c, LCD_I2C_ADDR, pData, 2, 50) != HAL_OK) {
        lcd_backoff = 1;
        lcd_backoff_until = HAL_GetTick() + LCD_BACKOFF_MS;
    }
}

static void Lcd_SendCmd(uint8_t cmd) {
    Lcd_Write4Bits(cmd & 0xF0, 0);
    Lcd_Write4Bits((cmd << 4) & 0xF0, 0);
}

static void Lcd_SendData(uint8_t data) {
    Lcd_Write4Bits(data & 0xF0, 1);
    Lcd_Write4Bits((data << 4) & 0xF0, 1);
}

void Lcd_Init(void) {                /* [SUA] bo tham so */
    lcd_hi2c = &hi2c1;               /* [SUA] dung I2C1 cua CubeMX */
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
    uint8_t i = 0;
    Lcd_SetCursor(row, 0);
    while (*str && i < LCD_COLS) {   /* [SUA] toi da 16 ky tu */
        Lcd_SendData((uint8_t)(*str++));
        i++;
    }
    while (i < LCD_COLS) {           /* [SUA] dem dau cach xoa chu cu */
        Lcd_SendData(' ');
        i++;
    }
}
