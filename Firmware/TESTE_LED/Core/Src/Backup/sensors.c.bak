/*
 * sensors.c
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#include "sensors.h"

static volatile uint8_t doorState = 0;
static volatile uint8_t windowState = 0;
static volatile uint8_t pirState = 0;

static volatile uint32_t lastDoorInterrupt = 0;
static volatile uint32_t lastWindowInterrupt = 0;
static volatile uint32_t lastPirInterrupt = 0;

#define SENSOR_DEBOUNCE_MS 50

void Sensors_Init(void)
{
    doorState = HAL_GPIO_ReadPin(SEN_PORTA_GPIO_Port, SEN_PORTA_Pin);
    windowState = HAL_GPIO_ReadPin(SEN_JANELA_GPIO_Port, SEN_JANELA_Pin);
    pirState = HAL_GPIO_ReadPin(PIR_GPIO_Port, PIR_Pin);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    uint32_t now = HAL_GetTick();

    if (GPIO_Pin == SEN_PORTA_Pin)
    {
        if (now - lastDoorInterrupt >= SENSOR_DEBOUNCE_MS)
        {
            doorState = HAL_GPIO_ReadPin(SEN_PORTA_GPIO_Port, SEN_PORTA_Pin);
            lastDoorInterrupt = now;
        }
    }

    else if (GPIO_Pin == SEN_JANELA_Pin)
    {
        if (now - lastWindowInterrupt >= SENSOR_DEBOUNCE_MS)
        {
            windowState = HAL_GPIO_ReadPin(SEN_JANELA_GPIO_Port, SEN_JANELA_Pin);
            lastWindowInterrupt = now;
        }
    }

    else if (GPIO_Pin == PIR_Pin)
    {
        if (now - lastPirInterrupt >= SENSOR_DEBOUNCE_MS)
        {
            pirState = HAL_GPIO_ReadPin(PIR_GPIO_Port, PIR_Pin);
            lastPirInterrupt = now;
        }
    }
}

void Sensors_Process(void)
{
    // Reservado para processamento futuro.
    // A máquina de estados utilizará os estados dos sensores.
}

SensorStatus Sensors_GetStatus(void)
{
    SensorStatus status;

    status.door = doorState;
    status.window = windowState;
    status.pir = pirState;

    return status;
}
