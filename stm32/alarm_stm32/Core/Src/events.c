#include "events.h"
#include "main.h"      /* keo theo stm32f1xx_hal.h va ham CMSIS (__get_PRIMASK...) */

/* Hang doi vong, nhieu nguon ghi (ngat PIR, ngat timer keypad, ngat UART),
 * mot noi doc (vong lap chinh). Dung vung gang (tat ngat tam thoi) cho don gian. */
static Event_t           s_q[EVENT_QUEUE_SIZE];
static volatile uint8_t  s_head = 0;   /* vi tri ghi */
static volatile uint8_t  s_tail = 0;   /* vi tri doc */
static volatile uint32_t s_dropped = 0;

int Event_Post(EventType_t type, char key)
{
    int ok = 0;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint8_t next = (uint8_t)((s_head + 1u) % EVENT_QUEUE_SIZE);
    if (next != s_tail) {
        s_q[s_head].type = type;
        s_q[s_head].key  = key;
        s_head = next;
        ok = 1;
    } else {
        s_dropped++;
    }

    __set_PRIMASK(primask);
    return ok;
}

int Event_Get(Event_t *out)
{
    int ok = 0;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (s_tail != s_head) {
        *out = s_q[s_tail];
        s_tail = (uint8_t)((s_tail + 1u) % EVENT_QUEUE_SIZE);
        ok = 1;
    }

    __set_PRIMASK(primask);
    return ok;
}

uint32_t Event_DroppedCount(void) { return s_dropped; }
