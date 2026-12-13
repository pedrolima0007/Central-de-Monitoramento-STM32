/*
 * lcd.c
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#include "lcd.h"
#include <string.h>

// Endereco I2C de 7 bits
static uint8_t lcdAddress;

// Ponteiro para o periférico I2C
static I2C_HandleTypeDef *lcdI2C;

// Controle do backlight
static uint8_t backlightState = 0x08;

// Bits do PCF8574
#define LCD_RS 0x01
#define LCD_EN 0x04

// Envia um byte ao PCF8574
static HAL_StatusTypeDef LCD_ExpanderWrite(uint8_t data)
{
    data |= backlightState;

    return HAL_I2C_Master_Transmit(
        lcdI2C,
        lcdAddress << 1,
        &data,
        1,
        100
    );
}

// Gera pulso de habilitacao
static HAL_StatusTypeDef LCD_EnablePulse(uint8_t data)
{
    HAL_StatusTypeDef status;

    status = LCD_ExpanderWrite(data | LCD_EN);

    if (status != HAL_OK)
        return status;

    HAL_Delay(1);

    status = LCD_ExpanderWrite(data & ~LCD_EN);

    HAL_Delay(1);

    return status;
}

// Envia um nibble de 4 bits
static HAL_StatusTypeDef LCD_Write4Bits(uint8_t data)
{
    HAL_StatusTypeDef status;

    status = LCD_ExpanderWrite(data);

    if (status != HAL_OK)
        return status;

    return LCD_EnablePulse(data);
}

// Envia comando ou dado
static HAL_StatusTypeDef LCD_Send(uint8_t value, uint8_t mode)
{
    uint8_t highNibble;
    uint8_t lowNibble;

    highNibble = value & 0xF0;
    lowNibble = (value << 4) & 0xF0;

    if (mode)
    {
        highNibble |= LCD_RS;
        lowNibble |= LCD_RS;
    }

    if (LCD_Write4Bits(highNibble) != HAL_OK)
        return HAL_ERROR;

    if (LCD_Write4Bits(lowNibble) != HAL_OK)
        return HAL_ERROR;

    return HAL_OK;
}

// Envia comando
static HAL_StatusTypeDef LCD_Command(uint8_t command)
{
    return LCD_Send(command, 0);
}

// Inicializa LCD
HAL_StatusTypeDef LCD_Init(I2C_HandleTypeDef *hi2c,
                           uint8_t address)
{
    lcdI2C = hi2c;
    lcdAddress = address;

    HAL_Delay(50);

    // Inicializacao em modo 4 bits
    if (LCD_Write4Bits(0x30) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(5);

    if (LCD_Write4Bits(0x30) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(1);

    if (LCD_Write4Bits(0x30) != HAL_OK)
        return HAL_ERROR;

    HAL_Delay(1);

    if (LCD_Write4Bits(0x20) != HAL_OK)
        return HAL_ERROR;

    // Interface 4 bits, 2 linhas, fonte 5x8
    LCD_Command(0x28);

    // Display ligado, cursor desligado
    LCD_Command(0x0C);

    // Limpa display
    LCD_Command(0x01);
    HAL_Delay(2);

    // Incremento automatico do cursor
    LCD_Command(0x06);

    return HAL_OK;
}

// Limpa display
void LCD_Clear(void)
{
    LCD_Command(0x01);
    HAL_Delay(2);
}

// Posiciona cursor
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    static const uint8_t rowOffsets[] = {
        0x00,
        0x40
    };

    if (row > 1 || col > 15)
        return;

    LCD_Command(0x80 | (rowOffsets[row] + col));
}

// Escreve caractere
void LCD_WriteChar(char character)
{
    LCD_Send((uint8_t)character, 1);
}

// Escreve string
void LCD_Print(char *str)
{
    while (*str)
    {
        LCD_WriteChar(*str);
        str++;
    }
}

// Controla iluminacao
void LCD_Backlight(uint8_t state)
{
    backlightState = state ? 0x08 : 0x00;

    LCD_ExpanderWrite(0x00);
}
