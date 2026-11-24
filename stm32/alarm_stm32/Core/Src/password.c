#include "password.h"
#include "pin_store.h"
#include <string.h>

/*
 * Xem giai thich LOI 6 trong password.h.
 * [SUA 24/11/2026] them: Password_Init(void), Password_SetPin, Password_Reset,
 *   Password_Length, va kiem tra khoa ban phim o dau Password_Feed.
 * [SUA 24/11/2026, dot 2] PIN luu trong Flash (pin_store.c): Password_Init nap lai PIN da luu,
 *   Password_Change doi + luu. Password_Check dung chung cho keypad (doi PIN) va lenh tu xa.
 */

static char master_pin[PIN_LENGTH + 1] = "1234";   /* PIN mac dinh */
static char input_buffer[PIN_LENGTH + 1];
static uint8_t input_len = 0;
static uint8_t wrong_attempts = 0;

void Password_Init(void) {                  /* [SUA] bo tham so const char* */
    char saved[PIN_LENGTH + 1];
    if (PinStore_Load(saved)) {             /* [SUA dot 2] co PIN da luu trong Flash thi dung PIN do */
        Password_SetPin(saved);
    }                                       /* khong co -> giu PIN mac dinh "1234" */
    wrong_attempts = 0;
    Password_Clear();
}

void Password_SetPin(const char *pin) {     /* [SUA] thay cho tham so cua Password_Init cu */
    if (pin && strlen(pin) == PIN_LENGTH) {
        strncpy(master_pin, pin, PIN_LENGTH);
        master_pin[PIN_LENGTH] = '\0';
    }
}

void Password_Clear(void) {
    memset(input_buffer, 0, sizeof(input_buffer));
    input_len = 0;
}

/* [SUA dot 2] Kiem tra PIN, KHONG doi trang thai (khong dem lan sai, khong khoa).
 * An toan goi tu ngat UART (chi so sanh 4 byte). */
uint8_t Password_Check(const char *pin) {
    return (pin != NULL && strlen(pin) == PIN_LENGTH &&
            strncmp(pin, master_pin, PIN_LENGTH) == 0) ? 1 : 0;
}

/* [SUA dot 2] Doi PIN: phai la dung PIN_LENGTH chu so. Chi doi trong RAM khi da ghi Flash thanh cong. */
uint8_t Password_Change(const char *new_pin) {
    if (new_pin == NULL || strlen(new_pin) != PIN_LENGTH) return 0;
    for (int i = 0; i < PIN_LENGTH; i++) {
        if (new_pin[i] < '0' || new_pin[i] > '9') return 0;
    }
    if (!PinStore_Save(new_pin)) return 0;
    Password_SetPin(new_pin);
    return 1;
}

/* [SUA] app_state.c goi ham nay khi vao DISARMED / ARMED / ENTRY_DELAY:
 * xoa bo dem VA so lan sai (mo khoa ban phim). */
void Password_Reset(void) {
    wrong_attempts = 0;
    Password_Clear();
}

/* [SUA] app_state.c dung de ve dau '*' tren LCD */
uint8_t Password_Length(void) {
    return input_len;
}

uint8_t Password_GetWrongCount(void) {
    return wrong_attempts;
}

PwResult_t Password_Feed(char k) {
    /* [SUA] da sai qua so lan cho phep: khoa ban phim, moi phim deu tra PW_LOCKED
     * cho den khi Password_Reset() (khi ve DISARMED, vd lenh /disarm tu xa). */
    if (wrong_attempts >= MAX_WRONG_TRIES) {
        return PW_LOCKED;
    }

    if (k == '*') {
        Password_Clear();
        return PW_NONE;
    }

    if (k == '#') {
        if (input_len < PIN_LENGTH) {
            wrong_attempts++;
            Password_Clear();
            return (wrong_attempts >= MAX_WRONG_TRIES) ? PW_LOCKED : PW_WRONG;
        }

        if (strncmp(input_buffer, master_pin, PIN_LENGTH) == 0) {
            wrong_attempts = 0;
            Password_Clear();
            return PW_OK;
        } else {
            wrong_attempts++;
            Password_Clear();
            return (wrong_attempts >= MAX_WRONG_TRIES) ? PW_LOCKED : PW_WRONG;
        }
    }

    if (k >= '0' && k <= '9') {
        if (input_len < PIN_LENGTH) {
            input_buffer[input_len++] = k;
            input_buffer[input_len] = '\0';
        }
    }

    return PW_NONE;
}
