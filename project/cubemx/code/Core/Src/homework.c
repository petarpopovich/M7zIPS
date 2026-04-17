/*
 * homework.c
 *
 *  Created on: Jan 6, 2022
 *      Author: Marko Micovic
 */

#include "homework.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stdlib.h>
#include <string.h>

#include "driver_lcd.h"
#include "driver_uart.h"
#include "driver_motor.h"
#include "driver_temp.h"

#define TEMP_OFF 0x90
#define AZIM_OFF 0x00
#define VELO_OFF 0x40

static void homeworkTask(void *parameters)
{
	LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | TEMP_OFF);
	char tempName[15] = "Temper: ";
	for (int i = 0; i < strlen(tempName); i++) LCD_CommandEnqueue(LCD_DATA, tempName[i]);

	LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | AZIM_OFF);
	char azimName[15] = "Azimut: ";
	for (int i = 0; i < strlen(azimName); i++) LCD_CommandEnqueue(LCD_DATA, azimName[i]);

	LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | VELO_OFF);
	char veloName[15] = "Brzina: ";
	for (int i = 0; i < strlen(veloName); i++) LCD_CommandEnqueue(LCD_DATA, veloName[i]);

	int temp_prev = -1;
	int azim_prev = -1;
	int velo_prev = -1;

	int prev_len = 0;

	while (1)
	{
		int temp = TEMP_GetCurrentValue();
		int azim = AZIM_GetCurrentValue();
		int velo = VELO_GetCurrentValue();

		if (temp != temp_prev || azim != azim_prev || velo != velo_prev)
		{
			temp_prev = temp;
			azim_prev = azim;
			velo_prev = velo;

			LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | TEMP_OFF | 0x0A);
			for (int i = 0; i < 6; i++) LCD_CommandEnqueue(LCD_DATA, ' ');
			char tempArr[6];
			itoa(temp, tempArr, 10);
			LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | TEMP_OFF | 0x0A);
			for (int i = 0; i < strlen(tempArr); i++) LCD_CommandEnqueue(LCD_DATA, tempArr[i]);

			LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | AZIM_OFF | 0x0A);
			for (int i = 0; i < 6; i++) LCD_CommandEnqueue(LCD_DATA, ' ');
			char azimArr[6];
			itoa(azim, azimArr, 10);
			LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | AZIM_OFF | 0x0A);
			for (int i = 0; i < strlen(azimArr); i++) LCD_CommandEnqueue(LCD_DATA, azimArr[i]);

			LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | VELO_OFF | 0x0A);
			for (int i = 0; i < 6; i++) LCD_CommandEnqueue(LCD_DATA, ' ');
			char veloArr[6];
			itoa(velo, veloArr, 10);
			LCD_CommandEnqueue(LCD_INSTRUCTION, LCD_SET_DD_RAM_ADDRESS_INSTRUCTION | VELO_OFF | 0x0A);
			for (int i = 0; i < strlen(veloArr); i++) LCD_CommandEnqueue(LCD_DATA, veloArr[i]);

			for (int i = 0; i < prev_len; i++) UART_AsyncTransmitCharacter('\b');
			prev_len = sizeof(tempArr) + sizeof(azimArr) + sizeof(veloArr) + 2;

			UART_AsyncTransmitString(azimArr);
			UART_AsyncTransmitCharacter('/');
			UART_AsyncTransmitString(veloArr);
			UART_AsyncTransmitCharacter('/');
			UART_AsyncTransmitString(tempArr);
		}

		vTaskDelay(pdMS_TO_TICKS(200));
	}
}

void homeworkInit()
{
	UART_Init();
	LCD_Init();
	TEMP_Init();
	xTaskCreate(homeworkTask, "HW_Task", 64, NULL, 5, NULL);
}

