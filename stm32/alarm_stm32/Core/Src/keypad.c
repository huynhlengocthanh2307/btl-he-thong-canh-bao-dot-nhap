#include "keypad.h"
#include "events.h"

static GPIO_TypeDef* ROW_PORTS[4] = {GPIOA, GPIOA, GPIOA, GPIOA};
static const uint16_t ROW_PINS[4] = {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3};

static GPIO_TypeDef* COL_PORTS[4] = {GPIOB, GPIOB, GPIOB, GPIOB};
static const uint16_t COL_PINS[4] = {GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15};

static const char KEY_MAP[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

static uint32_t last_scan = 0;
static char stable_key = '\0';
static char candidate_key = '\0';
static uint8_t debounce_count = 0;

void Keypad_Init(void) {
    for (int r = 0; r < 4; r++) {
        HAL_GPIO_WritePin(ROW_PORTS[r], ROW_PINS[r], GPIO_PIN_SET);
    }
    last_scan = 0;
    stable_key = '\0';
}

static char Keypad_ScanOnce(void) {
    char key = '\0';

    for (int r = 0; r < 4; r++) {
        HAL_GPIO_WritePin(ROW_PORTS[r], ROW_PINS[r], GPIO_PIN_RESET);
        for (volatile int d = 0; d < 20; d++);

        for (int c = 0; c < 4; c++) {
            if (HAL_GPIO_ReadPin(COL_PORTS[c], COL_PINS[c]) == GPIO_PIN_RESET) {
                key = KEY_MAP[r][c];
                break;
            }
        }

        HAL_GPIO_WritePin(ROW_PORTS[r], ROW_PINS[r], GPIO_PIN_SET);
        if (key != '\0') break;
    }
    return key;
}

void Keypad_Task(uint32_t now) {
    if (now - last_scan < 15) return;
    last_scan = now;

    char raw = Keypad_ScanOnce();

    if (raw == candidate_key) {
        if (debounce_count < 3) {
            debounce_count++;
            if (debounce_count == 3) {
                if (raw != stable_key) {
                    stable_key = raw;
                    if (stable_key != '\0') {
                        Event_Post(EVENT_KEYPAD, stable_key);
                    }
                }
            }
        }
    } else {
        candidate_key = raw;
        debounce_count = 0;
    }
}