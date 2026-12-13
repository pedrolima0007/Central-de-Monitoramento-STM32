/*
 * keypad.c
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */
#include "keypad.h"

static GPIO_TypeDef* rowPorts[4] = {
		ROW_1_GPIO_Port, ROW_2_GPIO_Port, ROW_3_GPIO_Port, ROW_4_GPIO_Port
};

static const uint16_t rowPins[4] = {
		ROW_1_Pin, ROW_2_Pin, ROW_3_Pin, ROW_4_Pin
};

static GPIO_TypeDef* colPorts[4] = {
		COLUMN_1_GPIO_Port, COLUMN_2_GPIO_Port, COLUMN_3_GPIO_Port, COLUMN_4_GPIO_Port
};

static const uint16_t colPins[4] = {
		COLUMN_1_Pin, COLUMN_2_Pin, COLUMN_3_Pin, COLUMN_4_Pin
};

static const char keyMap[4][4] = {
    {'D', 'C', 'B', 'A'},
    {'#', '9', '6', '3'},
    {'0', '8', '5', '2'},
    {'*', '7', '4', '1'}
};

#define DEBOUNCE_SAMPLES 3

static char candidateKey = '\0';
static char stableKey = '\0';
static uint8_t debounceCount = 0;

void Keypad_Init(void)
{
    // Todas as linhas começam em nível alto
    for (uint8_t i = 0; i < 4; i++)
    {
        HAL_GPIO_WritePin(rowPorts[i], rowPins[i], GPIO_PIN_SET);
    }

    candidateKey = '\0';
    stableKey = '\0';
    debounceCount = 0;
}

// Realiza uma leitura instantânea do teclado
static char Keypad_ReadRaw(void)
{
    char key = '\0';

    // Todas as linhas em nível alto
    for (uint8_t i = 0; i < 4; i++)
    {
        HAL_GPIO_WritePin(rowPorts[i], rowPins[i],GPIO_PIN_SET);
    }

    // Percorre as quatro linhas
    for (uint8_t row = 0; row < 4; row++)
    {
        // Ativa a linha atual em nível baixo
        HAL_GPIO_WritePin(rowPorts[row], rowPins[row],GPIO_PIN_RESET);

        // Verifica as colunas
        for (uint8_t col = 0; col < 4; col++)
        {
            if (HAL_GPIO_ReadPin(colPorts[col], colPins[col]) == GPIO_PIN_RESET)
            {
                key = keyMap[row][col];
                break;
            }
        }

        // Restaura a linha
        HAL_GPIO_WritePin(rowPorts[row], rowPins[row], GPIO_PIN_SET);

        if (key != '\0')
            break;
    }

    return key;
}

char Keypad_GetKey(void)
{
    char rawKey = Keypad_ReadRaw();

    // Verifica se a leitura permaneceu estável
    if (rawKey == candidateKey)
    {
        if (debounceCount < DEBOUNCE_SAMPLES)
            debounceCount++;
    }
    else
    {
        candidateKey = rawKey;
        debounceCount = 1;
    }

    // Confirma a alteração após o debounce
    if (debounceCount >= DEBOUNCE_SAMPLES)
    {
        if (stableKey != candidateKey)
        {
            stableKey = candidateKey;

            // Retorna apenas quando uma tecla é pressionada
            if (stableKey != '\0')
                return stableKey;
        }
    }

    return '\0';
}
