/*
 * May trang thai trung tam. Khong phu thuoc phan cung: chi goi cac ham trong
 * module_api.h va doc/ghi qua App_Handle()/App_Tick() nen test duoc tren may tinh.
 *
 *   DISARMED --(phim A | ARM tu xa)--> EXIT_DELAY --(het gio)--> ARMED
 *   ARMED --(PIR)--> ENTRY_DELAY --(het gio | sai qua so lan)--> ALARM
 *   ENTRY_DELAY / ARMED / ALARM --(dung mat khau | DISARM <PIN> tu xa)--> DISARMED
 *   DISARMED --(phim C)--> CHPIN_OLD -> CHPIN_NEW -> CHPIN_CONFIRM --> DISARMED (da doi PIN)
 *
 * [SUA 24/11/2026, dot 2]
 *   - Doi PIN tai cho bang keypad (phim C), luu Flash.
 *   - EVT_REMOTE_PINBAD: bao "PINBAD" cho ESP32 khi PIN tu xa sai.
 *   - Den vang: EXIT_DELAY nhap nhay cham, ENTRY_DELAY nhap nhay nhanh, ARMED sang dung.
 */
#include <string.h>
#include "app_state.h"
#include "app_config.h"
#include "module_api.h"
#include "password.h"      /* PIN_LENGTH */

static AppState_t s_state = ST_DISARMED;
static uint32_t   s_deadline = 0;      /* thoi diem het gio cua EXIT/ENTRY/CHPIN */

/* nhap nhay den vang */
static uint32_t s_blink_t = 0;
static uint8_t  s_blink_on = 0;

/* doi PIN tai cho */
static char     s_cp_buf[PIN_LENGTH + 1];   /* dang nhap */
static char     s_cp_new[PIN_LENGTH + 1];   /* PIN moi o buoc 2 */
static uint8_t  s_cp_n = 0;
static uint8_t  s_cp_fail = 0;
static uint8_t  s_cp_blocked = 0;
static uint32_t s_cp_block_until = 0;

/* so sanh thoi gian co xu ly tran so 32 bit */
static int time_reached(uint32_t now, uint32_t deadline)
{
    return (int32_t)(now - deadline) >= 0;
}

static int is_chpin_state(AppState_t s)
{
    return s == ST_CHPIN_OLD || s == ST_CHPIN_NEW || s == ST_CHPIN_CONFIRM;
}

static void report_state(void)
{
    switch (s_state) {
    case ST_DISARMED: Link_Send("DISARMED\n"); break;
    case ST_ARMED:    Link_Send("ARMED\n");    break;
    case ST_ALARM:    Link_Send("ALARM\n");    break;
    default: break;   /* EXIT/ENTRY/CHPIN: khong bao */
    }
}

static void show_disarmed(void)
{
    Buzzer_Set(0);
    Led_Show(0, 1, 0);
    Password_Reset();
    Lcd_Print(0, "DISARMED");
    Lcd_Print(1, "A:ARM C:NEW PIN");
}

static void enter_state(AppState_t s, uint32_t now_ms)
{
    s_state = s;
    switch (s) {
    case ST_DISARMED:
        show_disarmed();
        report_state();
        break;
    case ST_EXIT_DELAY:
        s_deadline = now_ms + EXIT_DELAY_MS;
        s_blink_t = now_ms; s_blink_on = 1;
        Buzzer_Set(0);
        Led_Show(0, 0, 1);
        Lcd_Print(0, "EXIT: LEAVE NOW");
        Lcd_Print(1, "");
        break;
    case ST_ARMED:
        Buzzer_Set(0);
        Led_Show(0, 0, 1);               /* sang dung */
        Password_Reset();
        Lcd_Print(0, "ARMED");
        Lcd_Print(1, "");
        report_state();
        break;
    case ST_ENTRY_DELAY:
        s_deadline = now_ms + ENTRY_DELAY_MS;
        s_blink_t = now_ms; s_blink_on = 1;
        Led_Show(0, 0, 1);
        Password_Reset();
        Lcd_Print(0, "ENTER PASSWORD");
        Lcd_Print(1, "PASS: ");
        break;
    case ST_ALARM:
        Buzzer_Set(1);
        Led_Show(1, 0, 0);
        Lcd_Print(0, "!!! ALARM !!!");
        Lcd_Print(1, "PASS: ");
        report_state();
        break;
    default: break;
    }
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

/* ---------- Xu ly phim mat khau (ARMED / ENTRY_DELAY / ALARM) ---------- */
static void handle_password_key(char key, uint32_t now_ms)
{
    PwResult_t r = Password_Feed(key);
    switch (r) {
    case PW_OK:
        enter_state(ST_DISARMED, now_ms);
        break;
    case PW_WRONG:
        Lcd_Print(1, "WRONG PASSWORD");
        break;
    case PW_LOCKED:
        if (s_state != ST_ALARM) enter_state(ST_ALARM, now_ms);
        Lcd_Print(1, "KEYPAD LOCKED");
        break;
    case PW_NONE:
    default:
        show_password_mask();
        break;
    }
}

/* ---------- Doi PIN tai cho ---------- */
static void show_cp_mask(void)
{
    char line[17] = "PIN: ";
    uint8_t i;
    for (i = 0; i < s_cp_n && i < PIN_LENGTH; i++) line[5 + i] = '*';
    line[5 + i] = '\0';
    Lcd_Print(1, line);
}

static void enter_chpin(AppState_t s, uint32_t now_ms)
{
    s_state = s;
    s_deadline = now_ms + CHPIN_TIMEOUT_MS;
    s_cp_n = 0;
    memset(s_cp_buf, 0, sizeof(s_cp_buf));
    Buzzer_Set(0);
    Led_Show(0, 1, 1);                       /* xanh + vang = dang cai dat */
    switch (s) {
    case ST_CHPIN_OLD:     Lcd_Print(0, "OLD PIN, THEN #"); break;
    case ST_CHPIN_NEW:     Lcd_Print(0, "NEW PIN, THEN #"); break;
    default:               Lcd_Print(0, "CONFIRM PIN, #");  break;
    }
    show_cp_mask();
}

/* Thoat che do doi PIN ve DISARMED, KHONG gui "DISARMED" cho ESP32 (tranh spam Telegram) */
static void end_chpin(const char *msg)
{
    s_state = ST_DISARMED;
    memset(s_cp_buf, 0, sizeof(s_cp_buf));
    memset(s_cp_new, 0, sizeof(s_cp_new));
    s_cp_n = 0;
    show_disarmed();
    if (msg) Lcd_Print(1, msg);
}

static void handle_chpin_key(char key, uint32_t now_ms)
{
    s_deadline = now_ms + CHPIN_TIMEOUT_MS;   /* con thao tac thi chua het gio */

    if (key == '*') { end_chpin("CANCELLED"); return; }

    if (key >= '0' && key <= '9') {
        if (s_cp_n < PIN_LENGTH) { s_cp_buf[s_cp_n++] = key; s_cp_buf[s_cp_n] = '\0'; }
        show_cp_mask();
        return;
    }
    if (key != '#') return;

    if (s_cp_n != PIN_LENGTH) {
        s_cp_n = 0; s_cp_buf[0] = '\0';
        Lcd_Print(1, "NEED 4 DIGITS");
        return;
    }

    switch (s_state) {
    case ST_CHPIN_OLD:
        if (Password_Check(s_cp_buf)) {
            s_cp_fail = 0;
            enter_chpin(ST_CHPIN_NEW, now_ms);
        } else if (++s_cp_fail >= CHPIN_MAX_FAIL) {
            s_cp_fail = 0;
            s_cp_blocked = 1;
            s_cp_block_until = now_ms + CHPIN_BLOCK_MS;
            end_chpin("CHANGE LOCKED");
        } else {
            s_cp_n = 0; s_cp_buf[0] = '\0';
            Lcd_Print(1, "WRONG PIN");
        }
        break;

    case ST_CHPIN_NEW:
        memcpy(s_cp_new, s_cp_buf, sizeof(s_cp_new));
        enter_chpin(ST_CHPIN_CONFIRM, now_ms);
        break;

    case ST_CHPIN_CONFIRM:
        if (memcmp(s_cp_buf, s_cp_new, PIN_LENGTH) != 0) {
            enter_chpin(ST_CHPIN_NEW, now_ms);
            Lcd_Print(1, "NOT MATCH");
        } else if (Password_Change(s_cp_new)) {
            end_chpin("PIN CHANGED");
        } else {
            end_chpin("SAVE FAILED");
        }
        break;

    default: break;
    }
}

/* ---------- Giao dien chinh ---------- */
void App_Init(void)
{
    s_cp_fail = 0;
    s_cp_blocked = 0;
    enter_state(ST_DISARMED, 0);
}

AppState_t App_GetState(void) { return s_state; }

void App_Handle(const Event_t *ev, uint32_t now_ms)
{
    switch (ev->type) {

    case EVT_KEY:
        if (s_state == ST_DISARMED) {
            if (ev->key == KEY_ARM) {
                enter_state(ST_EXIT_DELAY, now_ms);
            } else if (ev->key == KEY_CHPIN) {
                if (s_cp_blocked && !time_reached(now_ms, s_cp_block_until)) {
                    Lcd_Print(1, "CHANGE LOCKED");
                } else {
                    s_cp_blocked = 0;
                    enter_chpin(ST_CHPIN_OLD, now_ms);
                }
            }
        } else if (is_chpin_state(s_state)) {
            handle_chpin_key(ev->key, now_ms);
        } else if (s_state == ST_ARMED || s_state == ST_ENTRY_DELAY || s_state == ST_ALARM) {
            handle_password_key(ev->key, now_ms);
        }
        /* EXIT_DELAY: bo qua phim */
        break;

    case EVT_PIR:
        if (s_state == ST_ARMED) enter_state(ST_ENTRY_DELAY, now_ms);
        break;

    case EVT_REMOTE_ARM:
        if (s_state == ST_DISARMED) enter_state(ST_EXIT_DELAY, now_ms);
        else report_state();   /* da arm roi: bao lai trang thai hien tai */
        break;

    case EVT_REMOTE_DISARM:    /* PIN da duoc kiem tra (STM32 hoac ESP32) truoc khi phat su kien nay */
        if (s_state != ST_DISARMED) enter_state(ST_DISARMED, now_ms);
        else report_state();
        break;

    case EVT_REMOTE_PINBAD:
        Link_Send("PINBAD\n");
        break;

    case EVT_REMOTE_PHOTO:     /* ESP32 tu chup khi can; STM32 khong lam gi */
    case EVT_TIMEOUT:
    case EVT_NONE:
    default:
        break;
    }
}

void App_Tick(uint32_t now_ms)
{
    /* Het gio */
    if (s_state == ST_EXIT_DELAY && time_reached(now_ms, s_deadline)) {
        enter_state(ST_ARMED, now_ms);
    } else if (s_state == ST_ENTRY_DELAY && time_reached(now_ms, s_deadline)) {
        enter_state(ST_ALARM, now_ms);
    } else if (is_chpin_state(s_state) && time_reached(now_ms, s_deadline)) {
        end_chpin("TIMEOUT");
    }

    /* Den vang nhap nhay de phan biet EXIT_DELAY / ENTRY_DELAY / ARMED */
    if (s_state == ST_EXIT_DELAY || s_state == ST_ENTRY_DELAY) {
        uint32_t period = (s_state == ST_ENTRY_DELAY) ? BLINK_FAST_MS : BLINK_SLOW_MS;
        if ((uint32_t)(now_ms - s_blink_t) >= period) {
            s_blink_t = now_ms;
            s_blink_on = (uint8_t)!s_blink_on;
            Led_Show(0, 0, s_blink_on);
        }
    }
}
