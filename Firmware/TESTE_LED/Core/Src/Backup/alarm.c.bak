/*
 * alarm.c
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#include "alarm.h"

typedef enum
{
    ALARM_DISARMED,
    ALARM_ARMED,
    ALARM_TRIGGERED
} AlarmOutputState;

static AlarmOutputState outputState = ALARM_DISARMED;

static uint32_t lastBlink = 0;

void Alarm_Init(void)
{
    HAL_GPIO_WritePin(LED_VERDE_GPIO_Port, LED_VERDE_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED_VERMELHO_GPIO_Port, LED_VERMELHO_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);
}

void Alarm_SetDisarmed(void)
{
    outputState = ALARM_DISARMED;
}

void Alarm_SetArmed(void)
{
    outputState = ALARM_ARMED;
}

void Alarm_SetTriggered(void)
{
    outputState = ALARM_TRIGGERED;
}

void Alarm_Process(void)
{
    switch (outputState)
    {
        case ALARM_DISARMED:

        	HAL_GPIO_WritePin(LED_VERDE_GPIO_Port, LED_VERDE_Pin, GPIO_PIN_SET);
			HAL_GPIO_WritePin(LED_VERMELHO_GPIO_Port, LED_VERMELHO_Pin, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

            break;

        case ALARM_ARMED:

			HAL_GPIO_WritePin(LED_VERDE_GPIO_Port, LED_VERDE_Pin, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(LED_VERMELHO_GPIO_Port, LED_VERMELHO_Pin, GPIO_PIN_SET);
			HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_RESET);

            break;

        case ALARM_TRIGGERED:

            if (HAL_GetTick() - lastBlink >= 250)
            {
                lastBlink = HAL_GetTick();
                HAL_GPIO_TogglePin(LED_VERMELHO_GPIO_Port, LED_VERMELHO_Pin);
            }

            HAL_GPIO_WritePin(LED_VERDE_GPIO_Port, LED_VERDE_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, GPIO_PIN_SET);

            break;
    }
}
