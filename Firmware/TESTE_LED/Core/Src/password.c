/*
 * password.c
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#include "password.h"
#include <string.h>

// Senha padrão usando só as teclas que funcionam (7, 8, 9, 0)
static char senhaCorreta[PASSWORD_MAX_LEN + 1] = "7890";

static char entrada[PASSWORD_MAX_LEN + 1];
static uint8_t tamanho = 0;

void Password_Init(void)
{
    Password_Clear();
}

void Password_Clear(void)
{
    memset(entrada, 0, sizeof(entrada));
    tamanho = 0;
}

uint8_t Password_AddDigit(char digito)
{
    if (digito < '0' || digito > '9')
        return 0;                       // não é número

    if (tamanho >= PASSWORD_MAX_LEN)
        return 0;                       // já está no limite

    entrada[tamanho] = digito;
    tamanho++;
    entrada[tamanho] = '\0';
    return 1;
}

uint8_t Password_GetLength(void)
{
    return tamanho;
}

uint8_t Password_Check(void)
{
    uint8_t correta = (tamanho > 0) && (strcmp(entrada, senhaCorreta) == 0);

    Password_Clear();                   // sempre limpa depois de conferir
    return correta;
}

uint8_t Password_GetEntry(char *destino)
{
    uint8_t n = tamanho;

    strcpy(destino, entrada);
    Password_Clear();
    return n;
}

uint8_t Password_Compare(const char *senha)
{
    return (strcmp(senha, senhaCorreta) == 0);
}

uint8_t Password_Set(const char *novaSenha)
{
    size_t n = strlen(novaSenha);

    if (n < 4 || n > PASSWORD_MAX_LEN)
        return 0;                       // senha precisa ter de 4 a 8 dígitos

    for (size_t i = 0; i < n; i++)
    {
        if (novaSenha[i] < '0' || novaSenha[i] > '9')
            return 0;
    }

    strcpy(senhaCorreta, novaSenha);
    return 1;
}
