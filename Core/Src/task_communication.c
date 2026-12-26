#include "task_communication.h"
#include "rtc_if.h"

#define RX_BUF_SIZE    512
#define LINE_BUF_SIZE  128

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_rx;

static uint8_t  uart_ok = 0;
static uint8_t  rx_buf[RX_BUF_SIZE];
static char     line_buf[LINE_BUF_SIZE];
static uint16_t rx_pos  = 0;
static uint8_t  line_len = 0;

static void UART1_Init(void)
{
    GPIO_InitTypeDef g = {0};

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();

    g.Pin   = GPIO_PIN_9;
    g.Mode  = GPIO_MODE_AF_PP;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    g.Pull  = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin  = GPIO_PIN_10;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &g);

    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = 115200;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) {
        return;
    }
    uart_ok = 1;

    hdma_usart1_rx.Instance                 = DMA1_Channel5;
    hdma_usart1_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_usart1_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_usart1_rx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
    hdma_usart1_rx.Init.Mode                = DMA_CIRCULAR;
    hdma_usart1_rx.Init.Priority            = DMA_PRIORITY_HIGH;
    if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK) {
        return;
    }
    __HAL_LINKDMA(&huart1, hdmarx, hdma_usart1_rx);
    HAL_UART_Receive_DMA(&huart1, rx_buf, RX_BUF_SIZE);
}

void ESP32_SendRequest(const char *cmd)
{
    if (!uart_ok) {
        return;
    }
    HAL_UART_Transmit(&huart1, (uint8_t *)cmd, (uint16_t)strlen(cmd), 200);
}

static void ProcessLine(const char *line)
{
    if (strncmp(line, "TIME:", 5) == 0) {
        TimeInfo_t t;

        if (sscanf(line + 5, "%hu-%hhu-%hhu %hhu:%hhu:%hhu",
                   &t.year, &t.month, &t.day,
                   &t.hour, &t.minute, &t.second) == 6) {
            t.weekday = RTC_ComputeWeekday(t.year, t.month, t.day);
            RTC_SetTime(&t);
            osMutexAcquire(mutex_data, osWaitForever);
            g_time = t;
            osMutexRelease(mutex_data);
            osSemaphoreRelease(sem_time);
        }
    } else if (strncmp(line, "WEATHER:", 8) == 0) {
        char desc[24];
        int mn = 0, mx = 0, hu = 0;

        if (sscanf(line + 8, "%23[^,],%d,%d,%d", desc, &mn, &mx, &hu) == 4) {
            osMutexAcquire(mutex_data, osWaitForever);
            memset(&g_weather, 0, sizeof(g_weather));
            strncpy(g_weather.desc, desc, sizeof(g_weather.desc) - 1);
            g_weather.temp_min = (int8_t)mn;
            g_weather.temp_max = (int8_t)mx;
            g_weather.humi_out = (uint8_t)hu;
            osMutexRelease(mutex_data);
            osSemaphoreRelease(sem_weather);
        }
    }
}

void CommTask(void *arg)
{
    (void)arg;
    uint32_t last_time_req    = 0;
    uint32_t last_weather_req = 0;
    uint8_t  first            = 1;

    UART1_Init();

    for (;;) {

        if (uart_ok) {
            uint16_t avail = (uint16_t)((RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(&hdma_usart1_rx)) % RX_BUF_SIZE);
            while (rx_pos != avail) {
                char c = (char)rx_buf[rx_pos];
                rx_pos = (uint16_t)((rx_pos + 1) % RX_BUF_SIZE);
                if (c == '\n' || c == '\r') {
                    if (line_len > 0) {
                        line_buf[line_len] = '\0';
                        ProcessLine(line_buf);
                        line_len = 0;
                    }
                } else if (line_len < LINE_BUF_SIZE - 1) {
                    line_buf[line_len++] = c;
                }
            }
        }

        uint32_t now = osKernelGetTickCount();
        if (first) {
            ESP32_SendRequest("GETTIME\n");
            ESP32_SendRequest("GETWEATHER\n");
            last_time_req    = now;
            last_weather_req = now;
            first = 0;
        }
        if ((now - last_time_req) >= (10u * 60u * 1000u)) {
            ESP32_SendRequest("GETTIME\n");
            last_time_req = now;
        }
        if ((now - last_weather_req) >= (30u * 60u * 1000u)) {
            ESP32_SendRequest("GETWEATHER\n");
            last_weather_req = now;
        }

        osDelay(50);
    }
}
