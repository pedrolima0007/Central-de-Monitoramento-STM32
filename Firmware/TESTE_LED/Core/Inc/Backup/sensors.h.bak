/*
 * sensors.h
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#ifndef SENSORS_H
#define SENSORS_H

#include "main.h"

typedef struct
{
    uint8_t door;
    uint8_t window;
    uint8_t pir;
} SensorStatus;

void Sensors_Init(void);
void Sensors_Process(void);
SensorStatus Sensors_GetStatus(void);

#endif
