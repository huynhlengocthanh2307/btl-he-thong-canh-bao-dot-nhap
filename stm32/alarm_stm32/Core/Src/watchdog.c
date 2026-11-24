#include "watchdog.h"
#include "main.h"

/*
 * IWDG cau hinh thang ghi thanh ghi (khong can driver HAL_IWDG, khong phai bat module trong CubeMX).
 * LSI danh dinh 40 kHz (thuc te 30-60 kHz) chia 128 = 312.5 Hz; RLR = 2500 -> ~8 s (5.3-10.7 s).
 * Muc dich cua 8 s: vong lap binh thuong chay < 1 ms; cho du de LCD I2C bi loi van khong reset nham.
 */
void Wdg_Init(void)
{
    __HAL_DBGMCU_FREEZE_IWDG();       /* dung watchdog khi debug dung o breakpoint */

    IWDG->KR  = 0x5555u;              /* mo khoa PR, RLR */
    IWDG->PR  = 5u;                   /* chia 128 */
    IWDG->RLR = 2500u;
    uint32_t t0 = HAL_GetTick();
    while (IWDG->SR != 0u && (HAL_GetTick() - t0) < 100u) { }
    IWDG->KR  = 0xAAAAu;              /* nap */
    IWDG->KR  = 0xCCCCu;              /* chay (khong tat duoc nua cho den khi reset) */
}

void Wdg_Kick(void)
{
    IWDG->KR = 0xAAAAu;
}
