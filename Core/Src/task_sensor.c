#include "task_sensor.h"
#include "dht11.h"

void SensorTask(void *arg)
{
    (void)arg;
    float t = 0.0f, h = 0.0f;

    for (;;) {

        if (DHT11_Read(&t, &h) == 0) {

            osMutexAcquire(mutex_data, osWaitForever);
            g_temp_in = t;
            g_humi_in = h;
            osMutexRelease(mutex_data);
        }

        osDelay(2000);
    }
}
