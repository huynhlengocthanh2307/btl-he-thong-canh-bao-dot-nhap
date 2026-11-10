#ifndef EVENTS_H
#define EVENTS_H

#include <stdint.h>

typedef enum {
    EVENT_NONE = 0,
    EVENT_PIR,
    EVENT_KEYPAD,
    EVENT_TIMEOUT,
    EVENT_REMOTE_ARM,
    EVENT_REMOTE_DISARM
} event_type_t;

void Event_Post(event_type_t type, char data);

#endif // EVENTS_H