/*
 * State machine trung tam:
 *   DISARMED --(A / ARM tu xa)--> EXIT_DELAY --het gio--> ARMED
 *   ARMED --(PIR)--> ENTRY_DELAY --het gio--> ALARM
 *   ARMED / ENTRY_DELAY / ALARM --(dung mat khau hoac DISARM tu xa)--> DISARMED
 *   Khoa ban phim (sai qua nhieu lan) --> ALARM
 *
 * File nay khong dung thanh ghi hay thu vien STM32, chi goi module_api.h,
 * nen co the test tren may tinh (xem test_app_state.c).
 */
#include "app_state.h"
#include "app_config.h"
#include "module_api.h"

static AppState_t s_state = ST_DISARMED;
static uint32_t   s_deadline = 0;

/* Dung so sanh co dau de dung ca khi bo dem ms tran so (sau ~49 ngay) */
static int time_reached(uint32_t now, uint32_t deadline)
{
    return (int32_t)(now - deadline) >= 0;
}

/* Bao trang thai cho ESP32-CAM (chi cac trang thai ben vung) */
static void report_state(void)
{
    switch (s_state) {
    case ST_DISARMED: Link_Send("DISARMED\n"); break;
    case ST_ARMED:    Link_Send("ARMED\n");    break;
    case ST_ALARM:    Link_Send("ALARM\n");    break;
    default: break;
    }
}

static void enter_state(AppState_t s, uint32_t now)
{
    s_state = s;
    switch (s) {
    case ST_DISARMED:
        Buzzer_Set(0);
        Led_Show(0, 1, 0);           /* xanh la: DISARMED */
        Password_Reset();
        Lcd_Print(0, "DISARMED");
        Lcd_Print(1, "");
        break;
    case ST_EXIT_DELAY:
        s_deadline = now + EXIT_DELAY_MS;
        Led_Show(0, 0, 1);           /* vang: dang thoat */
        Lcd_Print(0, "EXIT: LEAVE NOW");
        Lcd_Print(1, "");
        break;
    case ST_ARMED:
        Led_Show(0, 0, 1);           /* vang: ARMED */
        Password_Reset();
        Lcd_Print(0, "ARMED");
        Lcd_Print(1, "");
        break;
    case ST_ENTRY_DELAY:
        s_deadline = now + ENTRY_DELAY_MS;
        Led_Show(0, 0, 1);           /* vang: dang cho nhap mat khau */
        Password_Reset();
        Lcd_Print(0, "ENTER PASSWORD");
        Lcd_Print(1, "PASS: ");
        break;
    case ST_ALARM:
        Buzzer_Set(1);
        Led_Show(1, 0, 0);           /* do: ALARM */
        Lcd_Print(0, "!!! ALARM !!!");
        Lcd_Print(1, "PASS: ");
        break;
    }
    report_state();
}

static void show_password_mask(void)
{
    char buf[17] = "PASS: ";
    uint8_t n = Password_Length();
    uint8_t i;
    if (n > 10) n = 10;
    for (i = 0; i < n; i++) buf[6 + i] = '*';
    buf[6 + n] = '\0';
    Lcd_Print(1, buf);
}

static void handle_password_key(char key, uint32_t now)
{
    switch (Password_Feed(key)) {
    case PW_OK:
        enter_state(ST_DISARMED, now);
        break;
    case PW_WRONG:
        Lcd_Print(1, "WRONG PASSWORD");
        break;
    case PW_LOCKED:
        if (s_state != ST_ALARM) enter_state(ST_ALARM, now);
        Lcd_Print(1, "KEYPAD LOCKED");
        break;
    case PW_NONE:
    default:
        show_password_mask();
        break;
    }
}

void App_Init(void)
{
    enter_state(ST_DISARMED, 0);
}

void App_Handle(const Event_t *ev, uint32_t now_ms)
{
    switch (ev->type) {

    case EVT_PIR:
        /* PIR chi co y nghia khi dang canh gac */
        if (s_state == ST_ARMED) enter_state(ST_ENTRY_DELAY, now_ms);
        break;

    case EVT_KEY:
        if (s_state == ST_DISARMED) {
            if (ev->key == KEY_ARM) enter_state(ST_EXIT_DELAY, now_ms);
        } else if (s_state == ST_ARMED ||
                   s_state == ST_ENTRY_DELAY ||
                   s_state == ST_ALARM) {
            handle_password_key(ev->key, now_ms);
        }
        /* ST_EXIT_DELAY: bo qua phim; muon huy thi dung lenh DISARM tu xa */
        break;

    case EVT_REMOTE_ARM:
        if (s_state == ST_DISARMED) enter_state(ST_EXIT_DELAY, now_ms);
        else                        report_state();  /* de ESP32 biet trang thai that */
        break;

    case EVT_REMOTE_DISARM:
        if (s_state != ST_DISARMED) enter_state(ST_DISARMED, now_ms);
        else                        report_state();
        break;

    case EVT_REMOTE_PHOTO:
        /* Chup anh la viec cua ESP32-CAM, STM32 khong lam gi them */
        break;

    case EVT_NONE:
    default:
        break;
    }
}

void App_Tick(uint32_t now_ms)
{
    if (s_state == ST_EXIT_DELAY && time_reached(now_ms, s_deadline)) {
        enter_state(ST_ARMED, now_ms);
    } else if (s_state == ST_ENTRY_DELAY && time_reached(now_ms, s_deadline)) {
        enter_state(ST_ALARM, now_ms);
    }
}

AppState_t App_GetState(void) { return s_state; }
