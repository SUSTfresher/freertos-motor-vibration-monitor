#include "stm32f10x.h"
#include "LED.h"
#include "Key.h"
#include "siic.h"
#include "MPU6050.h"
#include "OLED.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <math.h>
#include "MyProject.h"
#include "usart.h"
#include <stdlib.h>

#define SAMPLE_PERIOD_MS  10
#define WINDOW_SAMPLES    100

typedef struct
{
    int16_t Ax;
    int16_t Ay;
    int16_t Az;

    uint32_t Delta;
    uint32_t RMS;
    uint32_t Peak;
} MPU6050_Data_t;

static QueueHandle_t MPU6050Queue;
static volatile float target = 6.28f;

static void MotorTask(void *argument)
{
    TickType_t lastWakeTime;

    lastWakeTime = xTaskGetTickCount();

    while (1)
    {
        move(target);

        vTaskDelayUntil(
            &lastWakeTime,
            pdMS_TO_TICKS(1)
        );
    }
}

static void UartTask(void *argument)
{
    while (1)
    {
        if (USART_RX_STA & 0x8000)
        {
            if (USART_RX_BUF[0] == 'T')
            {
                target = (float)atof(
                    (const char *)(USART_RX_BUF + 1)
                );

                printf("target = %.2f\r\n", target);
            }

            USART_RX_STA = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void SensorTask(void *argument)
{
    MPU6050_Data_t data;

    int16_t lastAx = 0;
    int16_t lastAy = 0;
    int16_t lastAz = 0;
    uint8_t firstSample = 1;

    uint16_t sampleCount = 0;
    uint32_t windowPeak = 0;
    uint64_t sumSquare = 0;

    uint32_t latestRms = 0;
    uint32_t latestPeak = 0;

    while (1)
    {
        int32_t dx;
        int32_t dy;
        int32_t dz;

        MPU6050_GetData(
            &data.Ax,
            &data.Ay,
            &data.Az
        );

        if (firstSample)
        {
            data.Delta = 0;
            firstSample = 0;
        }
        else
        {
            dx = (int32_t)data.Ax - lastAx;
            dy = (int32_t)data.Ay - lastAy;
            dz = (int32_t)data.Az - lastAz;

            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            if (dz < 0) dz = -dz;

            data.Delta = dx + dy + dz;
        }

        lastAx = data.Ax;
        lastAy = data.Ay;
        lastAz = data.Az;

        if (data.Delta > windowPeak)
        {
            windowPeak = data.Delta;
        }

        sumSquare += (uint64_t)data.Delta * data.Delta;
        sampleCount++;

        if (sampleCount >= WINDOW_SAMPLES)
        {
            latestPeak = windowPeak;

            latestRms = (uint32_t)sqrtf(
                (float)sumSquare / WINDOW_SAMPLES
            );

            sampleCount = 0;
            windowPeak = 0;
            sumSquare = 0;
        }

        data.RMS = latestRms;
        data.Peak = latestPeak;

        printf(
            "DATA,%.2f,%d,%d,%d,%lu,%lu,%lu\r\n",
            target,
            data.Ax,
            data.Ay,
            data.Az,
            data.Delta,
            data.RMS,
            data.Peak
        );

        xQueueOverwrite(MPU6050Queue, &data);

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}

static void DisplayTask(void *argument)
{
    MPU6050_Data_t data;

    OLED_ShowString(1, 1, "Ax:");
    OLED_ShowString(2, 1, "Ay:");
    OLED_ShowString(3, 1, "Az:");

    while (1)
    {
        if (xQueueReceive(
                MPU6050Queue,
                &data,
                portMAX_DELAY) == pdPASS)
        {
            OLED_ShowSignedNum(1, 5, data.Ax, 5);
            OLED_ShowSignedNum(2, 5, data.Ay, 5);
            OLED_ShowSignedNum(3, 5, data.Az, 5);
        }
    }
}

int main(void)
{
	uart_init(115200);
	MPU6050_Init();
	OLED_Init();
	TIM2_PWM_Init();

	voltage_power_supply = 12.0f;
	voltage_limit = 2.5f;
	velocity_limit = 20.0f;
	controller = Type_velocity_openloop;
	pole_pairs = 7;

	MPU6050Queue = xQueueCreate(
    1,
    sizeof(MPU6050_Data_t)
);

	if (MPU6050Queue == NULL)
	{
			while (1)
			{
			}
	}
	
	xTaskCreate(
    SensorTask,
    "Sensor",
    256,
    NULL,
    2,
    NULL
);

xTaskCreate(
    DisplayTask,
    "Display",
    256,
    NULL,
    1,
    NULL
);
	
	xTaskCreate(
    MotorTask,
    "Motor",
    256,
    NULL,
    3,
    NULL
);
	
	xTaskCreate(
    UartTask,
    "Uart",
    256,
    NULL,
    1,
    NULL
);
	
	vTaskStartScheduler();
	
	while(1)
	{
		
	}
}
