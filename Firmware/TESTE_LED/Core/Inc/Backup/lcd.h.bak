/*
 * lcd.h
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#ifndef LCD_H
#define LCD_H

#include "main.h"

HAL_StatusTypeDef LCD_Init(I2C_HandleTypeDef *hi2c,
                           uint8_t address);

void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(char *str);
void LCD_WriteChar(char character);
void LCD_Backlight(uint8_t state);

#endif
