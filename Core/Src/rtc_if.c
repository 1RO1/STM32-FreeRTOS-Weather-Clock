#include "rtc_if.h"

RTC_HandleTypeDef hrtc;

static TimeInfo_t sw_time;
static uint8_t    rtc_ok = 0;

#define BKP_MAGIC_ALARM   0xA55A
#define BKP_MAGIC_TIME    0x5254

uint8_t RTC_ComputeWeekday(uint16_t y, uint8_t m, uint8_t d)
{
    static const uint8_t t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    int yy = y;
    int mm = m;
    if (mm < 3) {
        yy--;
    }

    int w = (yy + yy / 4 - yy / 100 + yy / 400 + t[mm - 1] + d) % 7;
    if (w < 0) {
        w += 7;
    }
    return (w == 0) ? 7 : (uint8_t)w;
}

static uint8_t SW_DaysInMonth(uint16_t y, uint8_t m)
{
    static const uint8_t dim[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if (m < 1 || m > 12) {
        return 31;
    }
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) {
        return 29;
    }
    return dim[m - 1];
}

static void SW_Time_Tick(void)
{
    if (++sw_time.second < 60) {
        return;
    }
    sw_time.second = 0;
    if (++sw_time.minute < 60) {
        return;
    }
    sw_time.minute = 0;
    if (++sw_time.hour < 24) {
        return;
    }
    sw_time.hour = 0;
    if (++sw_time.day > SW_DaysInMonth(sw_time.year, sw_time.month)) {
        sw_time.day = 1;
        if (++sw_time.month > 12) {
            sw_time.month = 1;
            sw_time.year++;
        }
    }
    sw_time.weekday = RTC_ComputeWeekday(sw_time.year, sw_time.month, sw_time.day);
}

static void RTC_ReadHw(TimeInfo_t *t)
{
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;

    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    t->hour    = sTime.Hours;
    t->minute  = sTime.Minutes;
    t->second  = sTime.Seconds;
    t->year    = 2000u + sDate.Year;
    t->month   = sDate.Month;
    t->day     = sDate.Date;
    t->weekday = RTC_ComputeWeekday(t->year, t->month, t->day);
}

void RTC_Init(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_BKP_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    RCC_OscInitTypeDef osc = {0};
    RCC_PeriphCLKInitTypeDef pclk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_LSI;
    osc.LSIState       = RCC_LSI_ON;
    if (HAL_RCC_OscConfig(&osc) == HAL_OK) {
        pclk.PeriphClockSelection = RCC_PERIPHCLK_RTC;
        pclk.RTCClockSelection    = RCC_RTCCLKSOURCE_LSI;
        HAL_RCCEx_PeriphCLKConfig(&pclk);
        hrtc.Init.AsynchPrediv = 39999u;
    }

    hrtc.Instance    = RTC;
    hrtc.Init.OutPut = RTC_OUTPUTSOURCE_NONE;
    if (HAL_RTC_Init(&hrtc) != HAL_OK) {
        rtc_ok = 0;
    } else {

        TimeInfo_t t;
        RTC_ReadHw(&t);
        rtc_ok = (t.year >= 2020 && t.year < 2100 && t.month >= 1 && t.month <= 12);
    }

    sw_time.year = 2026; sw_time.month = 1; sw_time.day = 1;
    sw_time.hour = 0; sw_time.minute = 0; sw_time.second = 0;
    sw_time.weekday = RTC_ComputeWeekday(2026, 1, 1);
    if (BKP->DR3 != BKP_MAGIC_TIME) {
        TimeInfo_t t0;
        t0.year    = 2026;
        t0.month   = 1;
        t0.day     = 1;
        t0.hour    = 0;
        t0.minute  = 0;
        t0.second  = 0;
        t0.weekday = RTC_ComputeWeekday(t0.year, t0.month, t0.day);
        if (rtc_ok) {
            RTC_SetTime(&t0);
        } else {
            sw_time = t0;
        }
        BKP->DR3 = BKP_MAGIC_TIME;
    }
}

void RTC_SetTime(const TimeInfo_t *t)
{
    sw_time = *t;
    if (!rtc_ok) {
        return;
    }
    RTC_DateTypeDef sDate;
    RTC_TimeTypeDef sTime;

    sDate.Year    = (uint8_t)(t->year % 100);
    sDate.Month   = t->month;
    sDate.Date    = t->day;
    sDate.WeekDay = t->weekday;
    HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    sTime.Hours   = t->hour;
    sTime.Minutes = t->minute;
    sTime.Seconds = t->second;
    HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
}

void RTC_GetTime(TimeInfo_t *t)
{
    if (!rtc_ok) {
        *t = sw_time;
        return;
    }
    RTC_ReadHw(t);
}

void RTC_TickSoftware(void)
{
    if (rtc_ok) {
        RTC_ReadHw(&sw_time);
    } else {
        SW_Time_Tick();
    }
}

void Alarm_Save(uint8_t hour, uint8_t min)
{
    BKP->DR1 = (uint16_t)(((uint16_t)hour << 8) | min);
    BKP->DR2 = BKP_MAGIC_ALARM;
}

void Alarm_Load(uint8_t *hour, uint8_t *min, uint8_t *valid)
{
    if (BKP->DR2 == BKP_MAGIC_ALARM) {
        *valid = 1;
        *hour  = (uint8_t)((BKP->DR1 >> 8) & 0xFF);
        *min   = (uint8_t)(BKP->DR1 & 0xFF);
    } else {
        *valid = 0;
        *hour  = 7;
        *min   = 30;
    }
}
