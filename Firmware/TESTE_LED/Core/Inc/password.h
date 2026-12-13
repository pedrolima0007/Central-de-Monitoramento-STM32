/*
 * password.h
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#ifndef PASSWORD_H
#define PASSWORD_H

#include "main.h"

#define PASSWORD_MAX_LEN 8

void    Password_Init(void);
void    Password_Clear(void);                 // apaga o que foi digitado
uint8_t Password_AddDigit(char digito);       // adiciona um dígito (0-9)
uint8_t Password_GetLength(void);             // quantos dígitos já foram digitados
uint8_t Password_Check(void);                 // 1 = senha correta, 0 = errada (limpa a entrada)
uint8_t Password_Set(const char *novaSenha);  // troca a senha (para o menu de configuração)
uint8_t Password_Compare(const char *senha);  // 1 = igual à senha atual (usado pela USB)
uint8_t Password_GetEntry(char *destino);     // copia o que foi digitado (destino com PASSWORD_MAX_LEN+1) e limpa

#endif
