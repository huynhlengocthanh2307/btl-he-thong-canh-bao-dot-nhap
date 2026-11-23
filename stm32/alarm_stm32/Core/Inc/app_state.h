#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdint.h>
#include "events.h"

typedef enum {
    ST_DISARMED = 0,
    ST_EXIT_DELAY,
    ST_ARMED,
    ST_ENTRY_DELAY,
    ST_ALARM
} AppState_t;

void       App_Init(void);
void       App_Handle(const Event_t *ev, uint32_t now_ms);  /* goi khi co su kien */
void       App_Tick(uint32_t now_ms);                       /* goi moi vong lap   */
AppState_t App_GetState(void);

#endif
