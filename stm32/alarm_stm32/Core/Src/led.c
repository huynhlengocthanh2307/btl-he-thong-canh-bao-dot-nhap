/*
 * Driver 3 LED theo so do PCB:
 *   LED_RED (PB8)  = ALARM
 *   LED_GRN (PB9)  = DISARMED
 *   LED_YEL (PB10) = ARMED / EXIT_DELAY / ENTRY_DELAY
 * Ghi 1 = sang (qua dien tro 330 ohm). Thay cho ban gia (weak) trong stubs.c.
 * Cac nhan LED_RED, LED_GRN, LED_YEL phai dat dung trong CubeMX (.ioc).
 */
#include "main.h"
#include "module_api.h"

static void write_led(GPIO_TypeDef *port, uint16_t pin, uint8_t on)
{
    HAL_GPIO_WritePin(port, pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Led_Show(uint8_t red, uint8_t green, uint8_t yellow)
{
    write_led(LED_RED_GPIO_Port, LED_RED_Pin, red);
    write_led(LED_GRN_GPIO_Port, LED_GRN_Pin, green);
    write_led(LED_YEL_GPIO_Port, LED_YEL_Pin, yellow);
}

void Led_Init(void)
{
    Led_Show(0, 0, 0);               /* luc khoi dong tat het */
}
