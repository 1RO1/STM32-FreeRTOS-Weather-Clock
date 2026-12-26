#include "task_alarm.h"
#include "rtc_if.h"

void AlarmTask(void *arg)
{
    (void)arg;
    uint32_t last_min = 0xFFFFFFFFu;

    for (;;) {
        TimeInfo_t t;
        uint8_t en, ah, am;

        RTC_TickSoftware();
        RTC_GetTime(&t);

        osMutexAcquire(mutex_data, osWaitForever);
        en = g_alarm_enabled;
        ah = g_alarm_hour;
        am = g_alarm_min;
        osMutexRelease(mutex_data);

        uint32_t cur_min = (uint32_t)t.hour * 60u + t.minute;
        if (cur_min != last_min) {
            if (en && t.hour == ah && t.minute == am) {
                Event_t ev = { EV_ALARM_TRIGGER, 0 };
                osMessageQueuePut(q_display, &ev, 0, 0);
            }
            last_min = cur_min;
        }

        osDelay(1000);
    }
}
