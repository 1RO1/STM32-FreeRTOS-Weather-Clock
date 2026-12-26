#ifndef __GLOBAL_H
#define __GLOBAL_H

#include "main.h"
#include "cmsis_os2.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define LCD_SCK_PIN    GPIO_PIN_5
#define LCD_MOSI_PIN   GPIO_PIN_7
#define LCD_DC_PIN     GPIO_PIN_2
#define LCD_RST_PIN    GPIO_PIN_3
#define LCD_BLK_PIN    GPIO_PIN_4
#define LCD_GPIO_PORT  GPIOA

#define ESP32_TX_PIN   GPIO_PIN_9
#define ESP32_RX_PIN   GPIO_PIN_10

#define KEY_MODE_PIN   GPIO_PIN_0
#define KEY_UP_PIN     GPIO_PIN_1
#define KEY_DOWN_PIN   GPIO_PIN_10
#define KEY_OK_PIN     GPIO_PIN_11
#define KEY_GPIO_PORT  GPIOB

#define LED_PIN        GPIO_PIN_13
#define LED_PORT       GPIOC

typedef enum {
    PAGE_TIME = 0,
    PAGE_WEATHER,
    PAGE_SET_ALARM,
    PAGE_ALARM_RING
} Page_t;

typedef enum {
    EV_KEY_MODE = 0,
    EV_KEY_UP,
    EV_KEY_DOWN,
    EV_KEY_OK,
    EV_KEY_MODE_LONG,
    EV_ALARM_TRIGGER
} EventId_t;

typedef struct {
    EventId_t id;
    uint8_t   val;
} Event_t;

typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
    uint8_t  weekday;
} TimeInfo_t;

typedef struct {
    char     desc[24];
    int8_t   temp_min;
    int8_t   temp_max;
    uint8_t  humi_out;
} WeatherInfo_t;

extern osSemaphoreId_t      sem_time;
extern osSemaphoreId_t      sem_weather;
extern osMutexId_t          mutex_data;
extern osMessageQueueId_t   q_display;

extern TimeInfo_t     g_time;
extern WeatherInfo_t  g_weather;
extern volatile float g_temp_in;
extern volatile float g_humi_in;
extern uint8_t        g_alarm_hour;
extern uint8_t        g_alarm_min;
extern uint8_t        g_alarm_enabled;

#define ARRAY_LEN(a)   (sizeof(a) / sizeof((a)[0]))

#endif
