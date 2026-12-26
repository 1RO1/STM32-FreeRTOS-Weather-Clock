#include "task_display.h"
#include "rtc_if.h"
#include "st7789.h"
#include "ui.h"

#define CARD_X       15
#define CARD_W       210

#define TIME_CARD_Y    15
#define TIME_CARD_H    90
#define INDOOR_CARD_Y  113
#define INDOOR_CARD_H  58
#define OUTDOOR_CARD_Y 179
#define OUTDOOR_CARD_H 48

#define TIME_TEXT_Y    (TIME_CARD_Y + 14)
#define DATE_TEXT_Y    (TIME_CARD_Y + 66)

#define C_TIME_BG      ST7789_Color888(248, 248, 248)
#define C_INDOOR_BG    ST7789_Color888(136, 217, 234)
#define C_OUTDOOR_BG   ST7789_Color888(254, 135, 75)
#define C_TEXT_DARK    ST7789_Color888(110, 110, 110)

#define SCREEN_OFF_TIMEOUT_MS  60000u

typedef struct {
    Page_t page;
    uint8_t set_alarm_field;
    uint8_t alarm_hour;
    uint8_t alarm_min;
    uint8_t ring_blink;
    uint32_t ring_start;
} DspState_t;

static const char *WEEK_CN[7] = { "一", "二", "三", "四", "五", "六", "日" };

static void FormatFloat1(char *out, float v)
{
    int neg = (v < 0.0f);
    float a = neg ? -v : v;
    int i = (int)a;
    int d = (int)(a * 10.0f) % 10;
    sprintf(out, "%s%d.%d", neg ? "-" : "", i, d);
}

static void Dsp_DrawTimeCard(const TimeInfo_t *t)
{
    char buf[32];
    uint16_t w;

    ui_draw_card(CARD_X, TIME_CARD_Y, CARD_W, TIME_CARD_H, C_TIME_BG);

    sprintf(buf, "%02u:%02u:%02u", (unsigned)t->hour, (unsigned)t->minute, (unsigned)t->second);
    w = (uint16_t)(strlen(buf) * ASCII_LARGE_W);
    ST7789_DrawTextLarge((uint16_t)((LCD_WIDTH - w) / 2), TIME_TEXT_Y, buf, ST7789_BLACK, 1);

    sprintf(buf, "%04u-%02u-%02u 星期%s", (unsigned)t->year, (unsigned)t->month, (unsigned)t->day,
            WEEK_CN[(t->weekday - 1) % 7]);
    w = ST7789_TextWidth(buf, 1);
    ST7789_DrawText((uint16_t)((LCD_WIDTH - w) / 2), DATE_TEXT_Y, buf, C_TEXT_DARK, 1);
}

static void Dsp_UpdateTimeCard(const TimeInfo_t *t)
{
    char buf[16];
    uint16_t w;

    char sep = (t->second % 2 == 0) ? ':' : ' ';

    sprintf(buf, "%02u%c%02u:%02u", (unsigned)t->hour, sep, (unsigned)t->minute, (unsigned)t->second);
    ST7789_FillRect(CARD_X, TIME_TEXT_Y - 6, CARD_W, ASCII_LARGE_H + 8, C_TIME_BG);
    w = (uint16_t)(strlen(buf) * ASCII_LARGE_W);
    ST7789_DrawTextLarge((uint16_t)((LCD_WIDTH - w) / 2), TIME_TEXT_Y, buf, ST7789_BLACK, 1);
}

static void Dsp_UpdateDateCard(const TimeInfo_t *t)
{
    char buf[32];
    uint16_t w;

    sprintf(buf, "%04u-%02u-%02u 星期%s", (unsigned)t->year, (unsigned)t->month, (unsigned)t->day,
            WEEK_CN[(t->weekday - 1) % 7]);
    ST7789_FillRect(CARD_X, DATE_TEXT_Y - 4, CARD_W, 20, C_TIME_BG);
    w = ST7789_TextWidth(buf, 1);
    ST7789_DrawText((uint16_t)((LCD_WIDTH - w) / 2), DATE_TEXT_Y, buf, C_TEXT_DARK, 1);
}

static void Dsp_DrawIndoorCard(void)
{
    char buf[32], ft[8];
    float t, h;

    osMutexAcquire(mutex_data, osWaitForever);
    t = g_temp_in;
    h = g_humi_in;
    osMutexRelease(mutex_data);

    ui_draw_card(CARD_X, INDOOR_CARD_Y, CARD_W, INDOOR_CARD_H, C_INDOOR_BG);

    ui_draw_weather_icon(CARD_X + 14, INDOOR_CARD_Y + 12, UI_ICON_THERMO, C_INDOOR_BG, 1);

    FormatFloat1(ft, t);
    sprintf(buf, "室内温度  %sC", ft);
    ST7789_DrawText(CARD_X + 48, INDOOR_CARD_Y + 10, buf, ST7789_BLACK, 1);

    sprintf(buf, "室内湿度  %d%%", (int)h);
    ST7789_DrawText(CARD_X + 48, INDOOR_CARD_Y + 32, buf, ST7789_BLACK, 1);
}

static void Dsp_DrawOutdoorCard(void)
{
    char buf[40], desc[24];
    int8_t mn, mx;
    uint8_t hu;
    TimeInfo_t t;
    UiIcon_t ic;

    osMutexAcquire(mutex_data, osWaitForever);
    strncpy(desc, g_weather.desc, sizeof(desc) - 1);
    desc[sizeof(desc) - 1] = '\0';
    mn = g_weather.temp_min;
    mx = g_weather.temp_max;
    hu = g_weather.humi_out;
    osMutexRelease(mutex_data);
    RTC_GetTime(&t);

    if (desc[0] == '\0') {
        strcpy(desc, "--");
    }

    ui_draw_card(CARD_X, OUTDOOR_CARD_Y, CARD_W, OUTDOOR_CARD_H, C_OUTDOOR_BG);

    ic = ui_icon_from_weather(desc, t.hour);
    ui_draw_weather_icon(CARD_X + 14, OUTDOOR_CARD_Y + 4, ic, C_OUTDOOR_BG, 1);

    sprintf(buf, "%s  %d~%dC  %d%%", desc, (int)mn, (int)mx, (int)hu);
    ST7789_DrawText(CARD_X + 48, OUTDOOR_CARD_Y + 16, buf, ST7789_BLACK, 1);
}

static void Dsp_DrawTimePage(void)
{
    TimeInfo_t t;
    RTC_GetTime(&t);
    ST7789_Fill(ST7789_BLACK);
    Dsp_DrawTimeCard(&t);
    Dsp_DrawIndoorCard();
    Dsp_DrawOutdoorCard();
}

static void Dsp_DrawWeatherPage(void)
{
    char buf[40], desc[24];
    int8_t mn, mx;
    uint8_t hu;
    uint16_t w;
    TimeInfo_t tm;
    UiIcon_t ic;

    osMutexAcquire(mutex_data, osWaitForever);
    strncpy(desc, g_weather.desc, sizeof(desc) - 1);
    desc[sizeof(desc) - 1] = '\0';
    mn = g_weather.temp_min;
    mx = g_weather.temp_max;
    hu = g_weather.humi_out;
    osMutexRelease(mutex_data);
    RTC_GetTime(&tm);

    if (desc[0] == '\0') {
        strcpy(desc, "--");
    }

    ST7789_Fill(ST7789_BLACK);
    ui_draw_card(15, 15, 210, 218, C_OUTDOOR_BG);

    ic = ui_icon_from_weather(desc, tm.hour);
    ui_draw_weather_icon(80, 22, ic, C_OUTDOOR_BG, 2);

    sprintf(buf, "城市:湘潭");
    w = ST7789_TextWidthMid(buf);
    ST7789_DrawTextMid((uint16_t)((LCD_WIDTH - w) / 2), 110, buf, ST7789_BLACK);

    sprintf(buf, "天气:%s", desc);
    w = ST7789_TextWidthMid(buf);
    ST7789_DrawTextMid((uint16_t)((LCD_WIDTH - w) / 2), 138, buf, ST7789_BLACK);

    sprintf(buf, "温度:%d~%dC", (int)mn, (int)mx);
    w = ST7789_TextWidthMid(buf);
    ST7789_DrawTextMid((uint16_t)((LCD_WIDTH - w) / 2), 166, buf, ST7789_BLACK);

    sprintf(buf, "湿度:%d%%", (int)hu);
    w = ST7789_TextWidthMid(buf);
    ST7789_DrawTextMid((uint16_t)((LCD_WIDTH - w) / 2), 194, buf, ST7789_BLACK);
}

#define ALARM_TITLE_Y   10
#define ALARM_TIME_Y    44
#define ALARM_HINT_Y   140

static void Dsp_DrawAlarmSetting(DspState_t *st)
{
    char buf[16];
    uint16_t w, x0;

    ST7789_FillRect(0, ALARM_TITLE_Y, LCD_WIDTH, 16, ST7789_BLACK);
    w = ST7789_TextWidth("闹钟设置", 1);
    ST7789_DrawText((LCD_WIDTH - w) / 2, ALARM_TITLE_Y, "闹钟设置", ST7789_YELLOW, 1);

    sprintf(buf, "%02u:%02u", (unsigned)st->alarm_hour, (unsigned)st->alarm_min);
    w  = ST7789_TextWidth(buf, 3);
    x0 = (LCD_WIDTH - w) / 2;
    ST7789_FillRect(0, ALARM_TIME_Y, LCD_WIDTH, 16 * 3, ST7789_BLACK);

    if (st->set_alarm_field == 0) {
        ST7789_FillRect(x0, ALARM_TIME_Y, 8 * 3 * 2, 16 * 3, ST7789_GRAY);
    } else {
        ST7789_FillRect(x0 + 8 * 3 * 3, ALARM_TIME_Y, 8 * 3 * 2, 16 * 3, ST7789_GRAY);
    }
    ST7789_DrawText(x0, ALARM_TIME_Y, buf, ST7789_WHITE, 3);

    ST7789_FillRect(0, ALARM_HINT_Y, LCD_WIDTH, 16, ST7789_BLACK);
    ST7789_DrawText(20, ALARM_HINT_Y, "UP/DOWN 修改", ST7789_GRAY, 1);
    ST7789_FillRect(0, ALARM_HINT_Y + 20, LCD_WIDTH, 16, ST7789_BLACK);
    ST7789_DrawText(20, ALARM_HINT_Y + 20, "OK 确认/切换", ST7789_GRAY, 1);
    ST7789_FillRect(0, ALARM_HINT_Y + 40, LCD_WIDTH, 16, ST7789_BLACK);
    ST7789_DrawText(20, ALARM_HINT_Y + 40, "MODE 长按退出", ST7789_GRAY, 1);
}

static void Dsp_DrawAlarmRing(DspState_t *st)
{
    uint16_t bg = st->ring_blink ? ST7789_RED : ST7789_BLACK;
    uint16_t fg = st->ring_blink ? ST7789_WHITE : ST7789_RED;
    const char *msg = "闹钟响起！";
    uint16_t w = ST7789_TextWidth(msg, 2);

    ST7789_Fill(bg);
    ST7789_DrawText((LCD_WIDTH - w) / 2, (LCD_HEIGHT - 16 * 2) / 2, msg, fg, 2);
}

static void Dsp_DrawPage(DspState_t *st)
{
    ST7789_Fill(ST7789_BLACK);
    switch (st->page) {
        case PAGE_TIME:      Dsp_DrawTimePage();     break;
        case PAGE_WEATHER:   Dsp_DrawWeatherPage();  break;
        case PAGE_SET_ALARM: Dsp_DrawAlarmSetting(st); break;
        case PAGE_ALARM_RING:Dsp_DrawAlarmRing(st);  break;
        default:             break;
    }
}

static void Dsp_HandleEvent(DspState_t *st, const Event_t *ev)
{
    switch (ev->id) {
        case EV_KEY_MODE:
            if (st->page == PAGE_ALARM_RING) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            } else if (st->page == PAGE_SET_ALARM) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            } else if (st->page == PAGE_TIME) {
                st->page = PAGE_WEATHER;
                Dsp_DrawPage(st);
            } else {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            }
            break;

        case EV_KEY_MODE_LONG:
            if (st->page == PAGE_ALARM_RING) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            } else if (st->page == PAGE_SET_ALARM) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            } else if (st->page == PAGE_TIME) {

                st->page = PAGE_SET_ALARM;
                osMutexAcquire(mutex_data, osWaitForever);
                st->alarm_hour = g_alarm_hour;
                st->alarm_min  = g_alarm_min;
                osMutexRelease(mutex_data);
                st->set_alarm_field = 0;
                Dsp_DrawPage(st);
            }
            break;

        case EV_KEY_UP:
            if (st->page == PAGE_SET_ALARM) {

                if (st->set_alarm_field == 0) {
                    st->alarm_hour = (uint8_t)((st->alarm_hour + 1) % 24);
                } else {
                    st->alarm_min = (uint8_t)((st->alarm_min + 1) % 60);
                }
                Dsp_DrawAlarmSetting(st);
            } else if (st->page == PAGE_ALARM_RING) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            }
            break;

        case EV_KEY_DOWN:
            if (st->page == PAGE_SET_ALARM) {

                if (st->set_alarm_field == 0) {
                    st->alarm_hour = (uint8_t)((st->alarm_hour + 23) % 24);
                } else {
                    st->alarm_min = (uint8_t)((st->alarm_min + 59) % 60);
                }
                Dsp_DrawAlarmSetting(st);
            } else if (st->page == PAGE_ALARM_RING) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            }
            break;

        case EV_KEY_OK:
            if (st->page == PAGE_SET_ALARM) {
                if (st->set_alarm_field == 0) {
                    st->set_alarm_field = 1;
                    Dsp_DrawAlarmSetting(st);
                } else {

                    Alarm_Save(st->alarm_hour, st->alarm_min);
                    osMutexAcquire(mutex_data, osWaitForever);
                    g_alarm_hour   = st->alarm_hour;
                    g_alarm_min    = st->alarm_min;
                    g_alarm_enabled = 1;
                    osMutexRelease(mutex_data);
                    st->page = PAGE_TIME;
                    Dsp_DrawPage(st);
                }
            } else if (st->page == PAGE_ALARM_RING) {
                st->page = PAGE_TIME;
                Dsp_DrawPage(st);
            }
            break;

        case EV_ALARM_TRIGGER:

            if (st->page != PAGE_ALARM_RING) {
                st->page = PAGE_ALARM_RING;
                st->ring_blink = 0;
                st->ring_start = osKernelGetTickCount();
                Dsp_DrawPage(st);
            }
            break;

        default:
            break;
    }
}

void DisplayTask(void *arg)
{
    (void)arg;
    DspState_t st;
    float last_t = -9999.0f, last_h = -9999.0f;
    uint32_t last_activity;
    uint8_t  screen_on = 1;
    uint32_t now;

    memset(&st, 0, sizeof(st));
    st.page = PAGE_TIME;
    last_activity = osKernelGetTickCount();
    Dsp_DrawPage(&st);

    for (;;) {
        Event_t ev;

        osStatus_t s = osMessageQueueGet(q_display, &ev, NULL, screen_on ? 100u : osWaitForever);
        now = osKernelGetTickCount();
        if (s == osOK) {
            if (ev.id == EV_ALARM_TRIGGER) {

                if (!screen_on) {
                    screen_on = 1;
                    ST7789_Backlight(1);
                }
                Dsp_HandleEvent(&st, &ev);
                last_activity = now;
            } else if (screen_on) {
                last_activity = now;
                Dsp_HandleEvent(&st, &ev);
            } else {

                screen_on = 1;
                ST7789_Backlight(1);
                last_activity = now;
                Dsp_DrawPage(&st);
            }
        }

        if (screen_on && st.page != PAGE_ALARM_RING &&
            (now - last_activity) >= SCREEN_OFF_TIMEOUT_MS) {
            screen_on = 0;
            ST7789_Backlight(0);
        }

        if (!screen_on) {
            continue;
        }

        if (osSemaphoreAcquire(sem_time, 0) == osOK) {
            if (st.page == PAGE_TIME) {
                TimeInfo_t t;
                RTC_GetTime(&t);
                Dsp_UpdateDateCard(&t);
            }
        }

        if (osSemaphoreAcquire(sem_weather, 0) == osOK) {
            if (st.page == PAGE_TIME) {
                Dsp_DrawOutdoorCard();
            } else if (st.page == PAGE_WEATHER) {
                Dsp_DrawPage(&st);
            }
        }

        if (st.page == PAGE_TIME) {
            static uint8_t last_sec = 0xFF;
            TimeInfo_t t;
            RTC_GetTime(&t);
            if (t.second != last_sec) {
                last_sec = t.second;
                Dsp_UpdateTimeCard(&t);
            }
            osMutexAcquire(mutex_data, osWaitForever);
            float ct = g_temp_in;
            float ch = g_humi_in;
            osMutexRelease(mutex_data);
            if (ct != last_t || ch != last_h) {
                last_t = ct;
                last_h = ch;
                Dsp_DrawIndoorCard();
            }
        }

        if (st.page == PAGE_ALARM_RING) {
            uint8_t blink = (uint8_t)(((now - st.ring_start) / 500u) & 1u);
            if (blink != st.ring_blink) {
                st.ring_blink = blink;
                Dsp_DrawAlarmRing(&st);
            }
        }
    }
}
