#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

#include "global.h"
#include "task_communication.h"
#include "task_sensor.h"
#include "task_key.h"
#include "task_alarm.h"
#include "task_display.h"

osSemaphoreId_t      sem_time;
osSemaphoreId_t      sem_weather;
osMutexId_t          mutex_data;
osMessageQueueId_t   q_display;

TimeInfo_t     g_time;
WeatherInfo_t  g_weather;
volatile float g_temp_in    = 0.0f;
volatile float g_humi_in    = 0.0f;
uint8_t        g_alarm_hour = 7;
uint8_t        g_alarm_min  = 30;
uint8_t        g_alarm_enabled = 0;

const osThreadAttr_t comm_attr = {
  .name = "comm",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
const osThreadAttr_t sensor_attr = {
  .name = "sensor",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
const osThreadAttr_t key_attr = {
  .name = "key",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
const osThreadAttr_t display_attr = {
  .name = "display",
  .stack_size = 768 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
const osThreadAttr_t alarm_attr = {
  .name = "alarm",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void);

void MX_FREERTOS_Init(void) {

  mutex_data = osMutexNew(NULL);

  sem_time    = osSemaphoreNew(1, 0, NULL);
  sem_weather = osSemaphoreNew(1, 0, NULL);

  q_display = osMessageQueueNew(16, sizeof(Event_t), NULL);

  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  osThreadNew(CommTask,    NULL, &comm_attr);
  osThreadNew(SensorTask,  NULL, &sensor_attr);
  osThreadNew(KeyTask,     NULL, &key_attr);
  osThreadNew(DisplayTask, NULL, &display_attr);
  osThreadNew(AlarmTask,   NULL, &alarm_attr);

}

void StartDefaultTask(void *argument)
{

  osThreadExit();

}
