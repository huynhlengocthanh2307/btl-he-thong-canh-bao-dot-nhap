#include "password.h"
#include <string.h>

static char master_pin[PIN_LENGTH + 1] = "1234";
static char input_buffer[PIN_LENGTH + 1];
static uint8_t input_len = 0;
static uint8_t wrong_attempts = 0;

void Password_Init(const char* default_pin) {
    if (default_pin && strlen(default_pin) == PIN_LENGTH) {
        strncpy(master_pin, default_pin, PIN_LENGTH);
        master_pin[PIN_LENGTH] = '\0';
    }
    wrong_attempts = 0;
    Password_Clear();
}

void Password_Clear(void) {
    memset(input_buffer, 0, sizeof(input_buffer));
    input_len = 0;
}

uint8_t Password_GetWrongCount(void) {
    return wrong_attempts;
}

pw_result_t Password_Feed(char k) {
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