#include "task_key.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    EventId_t     ev_short;
} KeyDef_t;

static const KeyDef_t keys[4] = {
    { KEY_GPIO_PORT, KEY_MODE_PIN,  EV_KEY_MODE },
    { KEY_GPIO_PORT, KEY_UP_PIN,    EV_KEY_UP   },
    { KEY_GPIO_PORT, KEY_DOWN_PIN,  EV_KEY_DOWN },
    { KEY_GPIO_PORT, KEY_OK_PIN,    EV_KEY_OK   },
};

#define DEBOUNCE_CNT      2
#define LONG_PRESS_MS     1000
#define REPEAT_DELAY_MS   500
#define REPEAT_INTERVAL_MS 200

void KeyTask(void *arg)
{
    (void)arg;

    uint8_t  cnt[4]        = {0};
    uint8_t  stable[4]     = {1, 1, 1, 1};
    uint32_t press_tick[4] = {0};
    uint8_t  long_done[4]  = {0};
    uint32_t last_rep[4]   = {0};
    int k;

    for (;;) {
        for (k = 0; k < 4; k++) {

            uint8_t level = (uint8_t)HAL_GPIO_ReadPin(keys[k].port, keys[k].pin);

            if (level == stable[k]) {
                cnt[k] = 0;
            } else {
                cnt[k]++;
                if (cnt[k] >= DEBOUNCE_CNT) {
                    stable[k] = level;
                    cnt[k] = 0;
                    if (level == 0) {

                        press_tick[k] = osKernelGetTickCount();
                        long_done[k]  = 0;
                        last_rep[k]   = press_tick[k];
                    } else {

                        if (!long_done[k]) {
                            Event_t ev = { keys[k].ev_short, 0 };
                            osMessageQueuePut(q_display, &ev, 0, 0);
                        }
                    }
                }
            }

            if (stable[k] == 0 && !long_done[k]) {
                if ((osKernelGetTickCount() - press_tick[k]) >= LONG_PRESS_MS) {
                    long_done[k] = 1;
                    if (keys[k].ev_short == EV_KEY_MODE) {

                        Event_t ev = { EV_KEY_MODE_LONG, 0 };
                        osMessageQueuePut(q_display, &ev, 0, 0);
                    }
                }
            }

            if (stable[k] == 0 && (keys[k].ev_short == EV_KEY_UP || keys[k].ev_short == EV_KEY_DOWN)) {
                uint32_t now = osKernelGetTickCount();
                if ((now - press_tick[k]) >= REPEAT_DELAY_MS &&
                    (now - last_rep[k]) >= REPEAT_INTERVAL_MS) {
                    last_rep[k] = now;
                    Event_t ev = { keys[k].ev_short, 0 };
                    osMessageQueuePut(q_display, &ev, 0, 0);
                }
            }
        }
        osDelay(20);
    }
}
