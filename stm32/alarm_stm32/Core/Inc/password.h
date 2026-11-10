#ifndef PASSWORD_H
#define PASSWORD_H

#include <stdint.h>

#define PIN_LENGTH          4
#define MAX_WRONG_TRIES     3

typedef enum {
    PW_NONE = 0,
    PW_OK,
    PW_WRONG,
    PW_LOCKED
} pw_result_t;

void Password_Init(const char* default_pin);
void Password_Clear(void);
pw_result_t Password_Feed(char k);
uint8_t Password_GetWrongCount(void);

#endif // PASSWORD_H