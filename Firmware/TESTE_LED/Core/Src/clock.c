/*
 * clock.c
 *
 *  Relógio de tempo real por software.
 *
 *  Base de tempo: TIM2 com clock de 72 MHz
 *    Prescaler 7199 -> 72 MHz / 7200  = 10 kHz (1 contagem a cada 0,1 ms)
 *    Period    9999 -> 10 kHz / 10000 = 1 Hz   (1 interrupção por segundo)
 *
 *  A cada interrupção, Clock_Tick() soma 1 segundo. A hora é guardada como
 *  "segundos desde a meia-noite" (0 a 86399) numa única variável de 32 bits,
 *  então a leitura no laço principal é sempre consistente (não dá para ler
 *  a hora no meio de uma atualização).
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#include "clock.h"

extern TIM_HandleTypeDef htim2;   // criado pelo CubeMX no main.c

#define SEGUNDOS_POR_DIA 86400UL

static volatile uint32_t segundosDoDia = 0;
static volatile uint8_t  novoSegundo   = 0;

/* Converte "HH:MM:SS" (a partir da posição p) em números */
static uint8_t DoisDigitos(const char *p, uint8_t *valor)
{
    if (p[0] < '0' || p[0] > '9' || p[1] < '0' || p[1] > '9')
        return 0;
    *valor = (uint8_t)((p[0] - '0') * 10 + (p[1] - '0'));
    return 1;
}

void Clock_Init(void)
{
    /* __TIME__ é a hora em que o código foi compilado, ex.: "16:25:03".
       Assim, logo depois de gravar, o relógio já fica praticamente certo. */
    if (!Clock_SetFromString(__TIME__))
        Clock_Set(0, 0, 0);
}

void Clock_Tick(void)
{
    uint32_t t = segundosDoDia + 1U;

    if (t >= SEGUNDOS_POR_DIA)
        t = 0;                          // 23:59:59 -> 00:00:00

    segundosDoDia = t;
    novoSegundo = 1;
}

void Clock_Get(uint8_t *h, uint8_t *m, uint8_t *s)
{
    uint32_t t = segundosDoDia;         // lê uma vez só (leitura atômica)

    *h = (uint8_t)(t / 3600U);
    *m = (uint8_t)((t / 60U) % 60U);
    *s = (uint8_t)(t % 60U);
}

uint8_t Clock_Set(uint8_t h, uint8_t m, uint8_t s)
{
    if (h > 23 || m > 59 || s > 59)
        return 0;

    /* Reinicia a contagem do TIM2 para o próximo segundo durar 1 s inteiro */
    __HAL_TIM_SET_COUNTER(&htim2, 0);

    segundosDoDia = (uint32_t)h * 3600U + (uint32_t)m * 60U + s;
    novoSegundo = 1;
    return 1;
}

uint8_t Clock_SetFromString(const char *texto)
{
    uint8_t h, m, s = 0;

    if (!DoisDigitos(&texto[0], &h) || texto[2] != ':' || !DoisDigitos(&texto[3], &m))
        return 0;

    if (texto[5] == ':')
    {
        if (!DoisDigitos(&texto[6], &s))
            return 0;
    }
    else if (texto[5] != '\0')
    {
        return 0;
    }

    return Clock_Set(h, m, s);
}

void Clock_Format(char *buf)
{
    uint8_t h, m, s;
    Clock_Get(&h, &m, &s);

    buf[0] = (char)('0' + h / 10);  buf[1] = (char)('0' + h % 10);
    buf[2] = ':';
    buf[3] = (char)('0' + m / 10);  buf[4] = (char)('0' + m % 10);
    buf[5] = ':';
    buf[6] = (char)('0' + s / 10);  buf[7] = (char)('0' + s % 10);
    buf[8] = '\0';
}

void Clock_FormatShort(char *buf)
{
    char completo[9];
    Clock_Format(completo);

    for (uint8_t i = 0; i < 5; i++)
        buf[i] = completo[i];
    buf[5] = '\0';
}

uint8_t Clock_NewSecond(void)
{
    if (novoSegundo)
    {
        novoSegundo = 0;
        return 1;
    }
    return 0;
}
