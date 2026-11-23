/*
 * Driver coi theo so do PCB: BUZZ_CTRL (PB1) qua R1, Q1.
 * 1 = coi keu, 0 = tat. Khoi tao ve 0 ngay luc dau.
 * Thay cho ban gia (weak) trong stubs.c.
 */
#include "main.h"
#include "module_api.h"

void Buzzer_Set(uint8_t on)
{
    HAL_GPIO_WritePin(BUZZ_CTRL_GPIO_Port, BUZZ_CTRL_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Buzzer_Init(void)
{
    Buzzer_Set(0);
}
