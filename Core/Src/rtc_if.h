#ifndef __RTC_IF_H
#define __RTC_IF_H

#include "global.h"

extern RTC_HandleTypeDef hrtc;

void RTC_Init(void);

void RTC_TickSoftware(void);

void RTC_SetTime(const TimeInfo_t *t);

void RTC_GetTime(TimeInfo_t *t);

uint8_t RTC_ComputeWeekday(uint16_t y, uint8_t m, uint8_t d);

void Alarm_Save(uint8_t hour, uint8_t min);

void Alarm_Load(uint8_t *hour, uint8_t *min, uint8_t *valid);

#endif
