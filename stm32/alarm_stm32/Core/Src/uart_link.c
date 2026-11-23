/*
 * Lien lac STM32 <-> ESP32-CAM qua USART1 (PA9 = TX, PA10 = RX), 115200 8N1.
 * Ban HAL: USART1 do CubeMX cau hinh (huart1), nhan bang HAL_UART_Receive_IT
 * tung byte. Khung tin: mot dong ket thuc bang '\n'.
 *   ESP32 -> STM32 : ARM, DISARM, PHOTO
 *   STM32 -> ESP32 : ALARM, ARMED, DISARMED
 *
 * CubeMX: USART1 Asynchronous, 115200, 8 bit, no parity, 1 stop,
 *         bat "USART1 global interrupt" trong tab NVIC.
 */
#include "uart_link.h"
#include "events.h"
#include "main.h"
#include <string.h>

#define LINK_LINE_MAX      16u          /* dai nhat 15 ky tu + '\0' */
#define TX_TIMEOUT_MS 100u

extern UART_HandleTypeDef huart1;  /* CubeMX sinh trong main.c */

static uint8_t s_rx_byte;
static char    s_line[LINK_LINE_MAX];
static uint8_t s_len = 0;
static uint8_t s_overflow = 0;

void Link_Init(void)
{
    HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
}

void Link_Send(const char *msg)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)msg, (uint16_t)strlen(msg), TX_TIMEOUT_MS);
}

static void parse_line(const char *s)
{
    if      (strcmp(s, "ARM")    == 0) Event_Post(EVT_REMOTE_ARM,    0);
    else if (strcmp(s, "DISARM") == 0) Event_Post(EVT_REMOTE_DISARM, 0);
    else if (strcmp(s, "PHOTO")  == 0) Event_Post(EVT_REMOTE_PHOTO,  0);
    /* chuoi la: bo qua */
}

/* Ghep tung byte thanh dong. Chay nhanh, goi tu callback ngat. */
void Link_RxByte(uint8_t c)
{
    if (c == '\r') return;

    if (c == '\n') {
        if (!s_overflow && s_len > 0) {
            s_line[s_len] = '\0';
            parse_line(s_line);
        }
        s_len = 0;
        s_overflow = 0;
        return;
    }

    if (s_len < LINK_LINE_MAX - 1u) s_line[s_len++] = (char)c;
    else                       s_overflow = 1;   /* dong qua dai: huy ca dong */
}

/* HAL goi ham nay khi nhan xong 1 byte (ngat). Phai ghi lai Receive_IT de nhan byte tiep. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        Link_RxByte(s_rx_byte);
        HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
    }
}

/* Loi UART (tran bo dem, nhieu...): HAL da xoa co loi, chi can bat lai nhan */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
    }
}
