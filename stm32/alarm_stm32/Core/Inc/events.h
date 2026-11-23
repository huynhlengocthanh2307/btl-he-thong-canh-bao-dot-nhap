#ifndef EVENTS_H
#define EVENTS_H
/*
 * Su kien dung chung giua cac module.
 * Module nao phat su kien thi goi Event_Post() (an toan khi goi tu ngat).
 * Vong lap chinh (main) lay ra bang Event_Get() va dua cho App_Handle().
 *
 *   Pir_*      -> Event_Post(EVT_PIR, 0)
 *   Keypad_*   -> Event_Post(EVT_KEY, 'phim')
 *   uart_link  -> EVT_REMOTE_ARM / EVT_REMOTE_DISARM / EVT_REMOTE_PHOTO
 */
#include <stdint.h>

typedef enum {
    EVT_NONE = 0,
    EVT_PIR,
    EVT_KEY,
    EVT_REMOTE_ARM,
    EVT_REMOTE_DISARM,
    EVT_REMOTE_PHOTO
} EventType_t;

typedef struct {
    EventType_t type;
    char        key;      /* chi dung khi type == EVT_KEY */
} Event_t;

#define EVENT_QUEUE_SIZE 16   /* chua duoc toi da (SIZE - 1) su kien */

int      Event_Post(EventType_t type, char key); /* 1 = OK, 0 = day (mat su kien) */
int      Event_Get(Event_t *out);                /* 1 = co su kien, 0 = rong       */
uint32_t Event_DroppedCount(void);               /* so su kien bi mat vi day hang  */

#endif
