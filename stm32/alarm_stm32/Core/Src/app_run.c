/*
 * Cau noi giua main.c do CubeMX sinh va code cua nhom.
 * Khong sua gi trong main.c ngoai 2 dong goi (nam trong khoi USER CODE nen
 * Cube sinh lai code cung khong mat).
 *
 * [SUA 24/11/2026] LOI 1: App_Loop() truoc day chi xu ly hang doi su kien,
 *   KHONG BAO GIO goi Keypad_Task() va Pir_Task() => ban phim khong duoc quet,
 *   khong co su kien phim nao => he thong khong the arm/nhap mat khau.
 *   CACH SUA (neu tu sua): (1) them #include "keypad.h" va #include "pir.h";
 *   (2) dau ham App_Loop() them: uint32_t now = HAL_GetTick();
 *       Keypad_Task(now);  Pir_Task(now);
 *   Hai ham nay phai duoc goi lien tuc (moi vong lap), khong dung delay.
 */
#include "app_run.h"
#include "main.h"
#include "events.h"
#include "app_state.h"
#include "module_api.h"
#include "keypad.h"     /* [SUA] de goi Keypad_Task() */
#include "pir.h"        /* [SUA] de goi Pir_Task()    */
#include "watchdog.h"   /* [SUA dot 2] IWDG */

void App_Setup(void)
{
    Lcd_Init();
    Buzzer_Init();
    Led_Init();
    Password_Init();
    Link_Init();
    Pir_Init();
    Keypad_Init();
    App_Init();
    Wdg_Init();     /* [SUA dot 2] bat watchdog SAU CUNG (Lcd_Init o tren co the mat ~vai tram ms) */
}

void App_Loop(void)
{
    Event_t ev;
    uint32_t now = HAL_GetTick();   /* [SUA] */

    Wdg_Kick();                     /* [SUA dot 2] bao watchdog: vong lap van song */

    Keypad_Task(now);               /* [SUA] quet phim, phat EVT_KEY            */
    Pir_Task(now);                  /* [SUA] loc PIR (khoi dong 30s + chong rung), phat EVT_PIR */

    while (Event_Get(&ev)) {
        App_Handle(&ev, HAL_GetTick());
    }
    App_Tick(HAL_GetTick());
}
