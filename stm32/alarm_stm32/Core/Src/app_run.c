/*
 * Cau noi giua main.c do CubeMX sinh va code cua nhom.
 * Khong sua gi trong main.c ngoai 2 dong goi (nam trong khoi USER CODE nen
 * Cube sinh lai code cung khong mat).
 */
#include "app_run.h"
#include "main.h"
#include "events.h"
#include "app_state.h"
#include "module_api.h"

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
}

void App_Loop(void)
{
    Event_t ev;
    while (Event_Get(&ev)) {
        App_Handle(&ev, HAL_GetTick());
    }
    App_Tick(HAL_GetTick());
}
