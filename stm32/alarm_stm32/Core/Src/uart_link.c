/*
 * Lien lac STM32 <-> ESP32-CAM qua USART1 (PA9 = TX, PA10 = RX), 115200 8N1.
 * Ban HAL: USART1 do CubeMX cau hinh (huart1), nhan bang HAL_UART_Receive_IT
 * tung byte. Khung tin: mot dong ket thuc bang '\n'.
 *   ESP32 -> STM32 : ARM, DISARM, PHOTO, va (tuy chon) "DISARM <PIN>" (vd "DISARM 1234")
 *   STM32 -> ESP32 : ALARM, ARMED, DISARMED, PINBAD (chi khi dung "DISARM <PIN>")
 *
 * [SUA 24/11/2026] Ho tro them "DISARM <PIN>": STM32 tu kiem tra PIN bang chinh mat khau
 *   keypad (mot nguon PIN duy nhat). Sai PIN -> phat EVT_REMOTE_PINBAD (state machine gui
 *   "PINBAD\n" cho ESP32). Sai REMOTE_PIN_MAX_FAIL lan lien tiep -> khoa lenh tu xa
 *   REMOTE_PIN_LOCK_MS. "DISARM" tran van duoc nhan de TUONG THICH firmware ESP32 hien tai;
 *   dat REMOTE_DISARM_REQUIRES_PIN = 1 trong app_config.h de tat che do tuong thich.
 *
 * CubeMX: USART1 Asynchronous, 115200, 8 bit, no parity, 1 stop,
 *         bat "USART1 global interrupt" trong tab NVIC.
 */
#include "uart_link.h"
#include "events.h"
#include "main.h"
#include "app_config.h"
#include "module_api.h"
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

/* Khoa lenh tu xa sau nhieu lan sai PIN lien tiep */
static uint8_t  s_rfail = 0;
static uint8_t  s_rlocked = 0;
static uint32_t s_rlock_until = 0;

static void remote_disarm(const char *pin)
{
    uint32_t now = HAL_GetTick();
    if (s_rlocked && (int32_t)(now - s_rlock_until) >= 0) { s_rlocked = 0; s_rfail = 0; }

    if (!s_rlocked && Password_Check(pin)) {
        s_rfail = 0;
        Event_Post(EVT_REMOTE_DISARM, 0);
        return;
    }
    if (!s_rlocked && ++s_rfail >= REMOTE_PIN_MAX_FAIL) {
        s_rlocked = 1;
        s_rlock_until = now + REMOTE_PIN_LOCK_MS;
    }
    Event_Post(EVT_REMOTE_PINBAD, 0);
}

static void parse_line(const char *s)
{
    if      (strcmp(s, "ARM")    == 0) Event_Post(EVT_REMOTE_ARM,    0);
    else if (strncmp(s, "DISARM ", 7) == 0) remote_disarm(s + 7);   /* [SUA] co PIN: STM32 kiem tra */
#if !REMOTE_DISARM_REQUIRES_PIN
    else if (strcmp(s, "DISARM") == 0) Event_Post(EVT_REMOTE_DISARM, 0); /* tuong thich ESP32 hien tai (ESP32 tu kiem tra PIN) */
#endif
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
