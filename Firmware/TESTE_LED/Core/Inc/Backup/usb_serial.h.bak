/*
 * usb_serial.h
 *
 *  Comunicação com o computador pela USB (porta COM virtual - CDC)
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#ifndef USB_SERIAL_H
#define USB_SERIAL_H

#include "main.h"

void USBSerial_Init(void);
void USBSerial_Process(void);                             // chamar no while(1)
void USBSerial_OnReceive(uint8_t *data, uint32_t length); // chamada pela USB (interrupção)
void USBSerial_SendLine(const char *text);                // envia uma linha para o PC
void USBSerial_SendEvent(const char *evento);             // envia "EVENTO=... HORA=HH:MM:SS"

#endif
