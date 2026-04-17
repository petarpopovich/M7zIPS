/*
 * driver_temp.c
 *
 *  Created on: Jan 6, 2022
 *      Author: Marko Micovic
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "adc.h"
#include "tim.h"
#include "timers.h"

// MAX VOLTAGE = 5V
#define MAX_VOLTAGE 5.0
// ADC RESOLUTION = 2^12 = 4096 (12-bit resolution)
#define RESOLUTION 4096.0

static TaskHandle_t TEMP_TaskHandle;
static QueueHandle_t TEMP_MailboxHandle;
static QueueHandle_t AZIM_MailboxHandle;

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	BaseType_t woken = pdFALSE;
	vTaskNotifyGiveFromISR(TEMP_TaskHandle, &woken);
	portYIELD_FROM_ISR(woken);
}

static float voltageThresholds[16] =
{ 0.52635, 0.8136, 1.0611, 1.36555, 1.74565, 1.9979, 2.4099, 2.88215, 3.3071,
		3.7009, 3.95155, 4.24015, 4.4637, 4.56805, 4.6344, 5 };
static float windBearings[16] =
{ 270, 315, 292.5, 0, 337.5, 225, 247.5, 45, 22.5, 180, 202.5, 135, 157.5, 90,
		67.5, 112.5 };
static float voltage2WindBearing(float voltage)
{
	for (uint32_t i = 0; i < 15; i++)
	{
		if (voltage < voltageThresholds[i])
		{
			return windBearings[i];
		}
	}
	return windBearings[15];
}

extern volatile int period_cnt;
size_t prev_ticks = 0;
float velocity;
volatile uint32_t last_capture_tick = 0;

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM1)
	{
		last_capture_tick = HAL_GetTick();
		float ticks = htim->Instance->CCR1 + period_cnt * 65536 - prev_ticks;
		period_cnt = 0;
		prev_ticks = htim->Instance->CCR1;
		velocity = 8000000 / ticks * 2.37;
	}
}

static void TEMP_Task(void *parameter)
{
	while (1)
	{
		HAL_ADC_Start_IT(&hadc1);
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

		float value = HAL_ADC_GetValue(&hadc1);
		value *= MAX_VOLTAGE / RESOLUTION;
		value *= 100;

		xQueueOverwrite(TEMP_MailboxHandle, &value);

		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
		vTaskDelay(pdMS_TO_TICKS(100));


		HAL_ADC_Start_IT(&hadc1);
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

		value = HAL_ADC_GetValue(&hadc1);
		value *= MAX_VOLTAGE / RESOLUTION;
		value = voltage2WindBearing(value);

		xQueueOverwrite(AZIM_MailboxHandle, &value);

		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
		vTaskDelay(pdMS_TO_TICKS(100));

		if (HAL_GetTick() - last_capture_tick > 500) velocity = 0;
	}
}

float TEMP_GetCurrentValue()
{
	float result = 0.0;
	xQueuePeek(TEMP_MailboxHandle, &result, portMAX_DELAY);
	return result;
}

float AZIM_GetCurrentValue()
{
	float result = 0.0;
	xQueuePeek(AZIM_MailboxHandle, &result, portMAX_DELAY);
	return result;
}

float VELO_GetCurrentValue()
{
	return velocity;
}

void ledTimer(TimerHandle_t t)
{
	if (VELO_GetCurrentValue() < 50) HAL_GPIO_WritePin(GPIOA, GPIO_PIN_13, GPIO_PIN_RESET);
	else HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_13);
}

void TEMP_Init()
{
	HAL_TIM_Base_Start_IT(&htim1);
	HAL_TIM_IC_Start_IT(&htim1, TIM_CHANNEL_1);
	TEMP_MailboxHandle = xQueueCreate(1, sizeof(float));
	AZIM_MailboxHandle = xQueueCreate(1, sizeof(float));
	xTaskCreate(TEMP_Task, "TEMP_Task", 64, NULL, 2, &TEMP_TaskHandle);
	TimerHandle_t ledT = xTimerCreate("timerLED", pdMS_TO_TICKS(500), pdTRUE, NULL, ledTimer);
	xTimerStart(ledT, portMAX_DELAY);
}
