/*
 * clock.h
 *
 *  Relógio de tempo real por software, com base de tempo no TIM2 (1 Hz)
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#ifndef CLOCK_H
#define CLOCK_H

#include "main.h"

void    Clock_Init(void);                              // começa na hora da compilação
void    Clock_Tick(void);                              // chamar 1x por segundo (interrupção do TIM2)
void    Clock_Get(uint8_t *h, uint8_t *m, uint8_t *s);
uint8_t Clock_Set(uint8_t h, uint8_t m, uint8_t s);    // 1 = ok, 0 = hora inválida
uint8_t Clock_SetFromString(const char *texto);        // "HH:MM:SS" ou "HH:MM"
void    Clock_Format(char *buf);                       // "HH:MM:SS" (buf com 9 posições)
void    Clock_FormatShort(char *buf);                  // "HH:MM"    (buf com 6 posições)
uint8_t Clock_NewSecond(void);                         // 1 se passou um segundo desde a última consulta

#endif
