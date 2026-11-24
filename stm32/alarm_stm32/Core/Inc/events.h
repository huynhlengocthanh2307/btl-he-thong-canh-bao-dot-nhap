#ifndef EVENTS_H
#define EVENTS_H

#include <stdint.h>

/*
 * Su kien dung chung giua cac module.
 * Module nao phat su kien thi goi Event_Post() (an toan khi goi tu ngat).
 * Vong lap chinh (main) lay ra bang Event_Get() va dua cho App_Handle().
 *
 *   Pir_*      -> Event_Post(EVT_PIR, 0)
 *   Keypad_*   -> Event_Post(EVT_KEY, 'phim')
 *   uart_link  -> EVT_REMOTE_ARM / EVT_REMOTE_DISARM / EVT_REMOTE_PHOTO / EVT_REMOTE_PINBAD
 */

typedef enum {
    EVT_NONE = 0,
    EVT_PIR,
    EVT_KEY,
    EVT_TIMEOUT,
    EVT_REMOTE_ARM,
    EVT_REMOTE_DISARM,
    EVT_REMOTE_PHOTO,
    EVT_REMOTE_PINBAD   /* [SUA] ESP32 gui "DISARM <pin>" nhung PIN sai -> state machine bao PINBAD lai */
} EventType_t;

/* Compatibility names for the incoming branch. */
#define EVENT_NONE        EVT_NONE
#define EVENT_PIR         EVT_PIR
#define EVENT_KEYPAD      EVT_KEY
#define EVENT_TIMEOUT     EVT_TIMEOUT
#define EVENT_REMOTE_ARM  EVT_REMOTE_ARM
#define EVENT_REMOTE_DISARM EVT_REMOTE_DISARM
typedef EventType_t event_type_t;

typedef struct {
    EventType_t type;
    char        key;      /* chi dung khi type == EVT_KEY */
} Event_t;

#define EVENT_QUEUE_SIZE 16   /* chua duoc toi da (SIZE - 1) su kien */

int      Event_Post(EventType_t type, char key); /* 1 = OK, 0 = day (mat su kien) */
int      Event_Get(Event_t *out);                /* 1 = co su kien, 0 = rong       */
uint32_t Event_DroppedCount(void);               /* so su kien bi mat vi day hang  */

#endif // EVENTS_H

