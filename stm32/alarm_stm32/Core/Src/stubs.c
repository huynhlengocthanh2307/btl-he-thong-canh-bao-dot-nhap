/*
 * Ban GIA (weak) cua cac module nguoi khac. Khi nguoi do nop file that
 * (khong weak) thi bo linker tu chon ban that va bo qua ban nay.
 * Muc dich: nguoi 3 build va test duoc state machine ngay tu tuan 1.
 */
#include "module_api.h"
#include <string.h>

#define WEAK __attribute__((weak))

WEAK void Pir_Init(void)     { }
WEAK void Keypad_Init(void)  { }
WEAK void Lcd_Init(void)     { }
WEAK void Buzzer_Init(void)  { }
WEAK void Led_Init(void)     { }
WEAK void Lcd_Print(uint8_t row, const char *text) { (void)row; (void)text; }
WEAK void Buzzer_Set(uint8_t on) { (void)on; }
WEAK void Led_Show(uint8_t r, uint8_t g, uint8_t y) { (void)r; (void)g; (void)y; }

/* Mat khau tam "1234", xac nhan bang '#', '*' de xoa, khoa sau 3 lan sai */
static char    s_buf[8];
static uint8_t s_n = 0, s_wrong = 0;

WEAK void Password_Init(void)  { s_n = 0; s_wrong = 0; }
WEAK void Password_Reset(void) { s_n = 0; s_wrong = 0; }   /* xoa ca so lan sai: khoa tu mo khi ve Disarmed */
WEAK uint8_t Password_Length(void) { return s_n; }
WEAK uint8_t Password_Check(const char *pin) { return pin && strcmp(pin, "1234") == 0; }
WEAK uint8_t Password_Change(const char *new_pin) { (void)new_pin; return 0; }

WEAK PwResult_t Password_Feed(char key)
{
    if (s_wrong >= 3) return PW_LOCKED;
    if (key == '*') { s_n = 0; return PW_NONE; }
    if (key >= '0' && key <= '9') {
        if (s_n < sizeof(s_buf) - 1) s_buf[s_n++] = key;
        return PW_NONE;
    }
    if (key == '#') {
        int ok = (s_n == 4) && (memcmp(s_buf, "1234", 4) == 0);
        s_n = 0;
        if (ok) { s_wrong = 0; return PW_OK; }
        return (++s_wrong >= 3) ? PW_LOCKED : PW_WRONG;
    }
    return PW_NONE;
}
