/*
 * usb_serial.c
 *
 *  Comunicação com o computador pela USB (porta COM virtual - CDC)
 *
 *  Recepção: a interrupção da USB só guarda os bytes num buffer circular;
 *  os comandos são montados e executados no while(1), sem travar nada.
 *  Transmissão: as mensagens entram numa fila e saem uma por vez quando a
 *  USB estiver livre. Sem PC conectado, as mensagens são descartadas.
 *
 *  Protocolo (texto, um comando por linha, terminado com Enter):
 *    AJUDA                  lista os comandos
 *    STATUS                 estado do sistema e dos sensores
 *    SENSORES               só os sensores
 *    ARMAR=7890             arma o sistema (precisa da senha)
 *    DESARMAR=7890          desarma o sistema (precisa da senha)
 *    SENHA=7890,1234        troca a senha (senha atual, senha nova)
 *    HORA                   mostra a hora atual
 *    HORA=HH:MM:SS          acerta o relógio
 *
 *  Eventos enviados sozinhos pela placa:
 *    EVENTO=ARMADO HORA=HH:MM:SS | EVENTO=DESARMADO ... | EVENTO=SENHA_ERRADA ...
 *    EVENTO=DISPARO MOTIVO=... HORA=HH:MM:SS
 *
 *  Created on: 11 de dez. de 2026
 *      Author: Pedro Lima
 */

#include "usb_serial.h"
#include "usbd_cdc_if.h"
#include "sensors.h"
#include "password.h"
#include "clock.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define RX_BUFFER_SIZE   128U
#define COMMAND_SIZE      48U
#define TX_QUEUE_SLOTS     8U
#define TX_MESSAGE_SIZE   80U

/* ----- Recepção: buffer circular preenchido na interrupção ----- */
static uint8_t           rxBuffer[RX_BUFFER_SIZE];
static volatile uint16_t rxHead = 0;
static volatile uint16_t rxTail = 0;

static char     comando[COMMAND_SIZE];
static uint16_t comandoLen = 0;
static uint8_t  comandoGrandeDemais = 0;

/* ----- Transmissão: fila de mensagens ----- */
static char    txFila[TX_QUEUE_SLOTS][TX_MESSAGE_SIZE];
static uint8_t txHead = 0, txTail = 0, txCount = 0;
static char    txAtual[TX_MESSAGE_SIZE];   // precisa continuar válido durante o envio

/* Mesma lógica usada no main.c (1 = aberta) */
#define TEXTO_ABERTA(v)   ((v) ? "ABERTA" : "FECHADA")


void USBSerial_Init(void)
{
    rxHead = rxTail = 0;
    comandoLen = 0;
    comandoGrandeDemais = 0;
    txHead = txTail = txCount = 0;
}

/* Chamada dentro de CDC_Receive_FS (interrupção): só guarda os bytes */
void USBSerial_OnReceive(uint8_t *data, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
    {
        uint16_t prox = (uint16_t)((rxHead + 1U) % RX_BUFFER_SIZE);
        if (prox != rxTail)             // buffer cheio: descarta o byte
        {
            rxBuffer[rxHead] = data[i];
            rxHead = prox;
        }
    }
}

static uint8_t PegarByte(uint8_t *b)
{
    if (rxHead == rxTail) return 0;
    *b = rxBuffer[rxTail];
    rxTail = (uint16_t)((rxTail + 1U) % RX_BUFFER_SIZE);
    return 1;
}

void USBSerial_SendLine(const char *text)
{
    if (!CDC_IsConnected_FS()) return;  // sem PC: nem guarda
    if (txCount >= TX_QUEUE_SLOTS) return;

    snprintf(txFila[txHead], TX_MESSAGE_SIZE, "%s\r\n", text);
    txHead = (uint8_t)((txHead + 1U) % TX_QUEUE_SLOTS);
    txCount++;
}

void USBSerial_SendEvent(const char *evento)
{
    char msg[TX_MESSAGE_SIZE];
    char hora[9];

    Clock_Format(hora);
    snprintf(msg, sizeof(msg), "EVENTO=%s HORA=%s", evento, hora);
    USBSerial_SendLine(msg);
}

static void EnviarFila(void)
{
    if (txCount == 0U) return;

    if (!CDC_IsConnected_FS())
    {
        txHead = txTail = txCount = 0;  // PC desconectou: limpa a fila
        return;
    }

    if (CDC_IsTxBusy_FS()) return;      // tenta de novo na próxima volta

    memcpy(txAtual, txFila[txTail], TX_MESSAGE_SIZE);

    if (CDC_Transmit_FS((uint8_t *)txAtual, (uint16_t)strlen(txAtual)) == USBD_OK)
    {
        txTail = (uint8_t)((txTail + 1U) % TX_QUEUE_SLOTS);
        txCount--;
    }
}

static void ExecutarComando(char *cmd)
{
    char resp[TX_MESSAGE_SIZE];
    SensorStatus s;

    if (strcmp(cmd, "AJUDA") == 0 || strcmp(cmd, "HELP") == 0)
    {
        USBSerial_SendLine("COMANDOS: AJUDA, STATUS, SENSORES, HORA, HORA=HH:MM:SS,");
        USBSerial_SendLine("ARMAR=SENHA, DESARMAR=SENHA, SENHA=ATUAL,NOVA");
    }
    else if (strcmp(cmd, "STATUS") == 0)
    {
        char hora[9];
        Clock_Format(hora);
        s = Sensors_GetStatus();
        snprintf(resp, sizeof(resp), "ESTADO=%s PORTA=%s JANELA=%s PIR=%u HORA=%s",
                 Sistema_EstadoTexto(), TEXTO_ABERTA(s.door),
                 TEXTO_ABERTA(s.window), s.pir, hora);
        USBSerial_SendLine(resp);
    }
    else if (strcmp(cmd, "HORA") == 0)
    {
        char hora[9];
        Clock_Format(hora);
        snprintf(resp, sizeof(resp), "HORA=%s", hora);
        USBSerial_SendLine(resp);
    }
    else if (strncmp(cmd, "HORA=", 5) == 0)
    {
        if (Clock_SetFromString(&cmd[5]))
        {
            char hora[9];
            Clock_Format(hora);
            snprintf(resp, sizeof(resp), "OK HORA=%s", hora);
            USBSerial_SendLine(resp);
            Sistema_AtualizarTela();     // mostra a hora nova no LCD na hora
        }
        else
        {
            USBSerial_SendLine("ERRO USE HORA=HH:MM:SS");
        }
    }
    else if (strcmp(cmd, "SENSORES") == 0)
    {
        s = Sensors_GetStatus();
        snprintf(resp, sizeof(resp), "PORTA=%s JANELA=%s PIR=%u",
                 TEXTO_ABERTA(s.door), TEXTO_ABERTA(s.window), s.pir);
        USBSerial_SendLine(resp);
    }
    else if (strncmp(cmd, "ARMAR=", 6) == 0)
    {
        if (!Password_Compare(&cmd[6]))      USBSerial_SendLine("ERRO SENHA INCORRETA");
        else if (Sistema_Armar())            USBSerial_SendLine("OK ARMADO");
        else                                 USBSerial_SendLine("ERRO JA ESTA ARMADO OU DISPARADO");
    }
    else if (strncmp(cmd, "DESARMAR=", 9) == 0)
    {
        if (!Password_Compare(&cmd[9]))      USBSerial_SendLine("ERRO SENHA INCORRETA");
        else if (Sistema_Desarmar())         USBSerial_SendLine("OK DESARMADO");
        else                                 USBSerial_SendLine("ERRO JA ESTA DESARMADO");
    }
    else if (strncmp(cmd, "SENHA=", 6) == 0)
    {
        char *virgula = strchr(&cmd[6], ',');

        if (virgula == NULL)
        {
            USBSerial_SendLine("ERRO USE SENHA=ATUAL,NOVA");
            return;
        }
        *virgula = '\0';                     // separa atual e nova

        if (!Password_Compare(&cmd[6]))      USBSerial_SendLine("ERRO SENHA ATUAL INCORRETA");
        else if (Password_Set(virgula + 1))  USBSerial_SendLine("OK SENHA ALTERADA");
        else                                 USBSerial_SendLine("ERRO NOVA SENHA: 4 A 8 NUMEROS");
    }
    else
    {
        USBSerial_SendLine("ERRO COMANDO DESCONHECIDO (DIGITE AJUDA)");
    }
}

void USBSerial_Process(void)
{
    uint8_t b;

    EnviarFila();

    while (PegarByte(&b))
    {
        if (b == '\r' || b == '\n')
        {
            if (comandoGrandeDemais)
            {
                comandoGrandeDemais = 0;
                comandoLen = 0;
                USBSerial_SendLine("ERRO COMANDO MUITO LONGO");
                return;
            }
            if (comandoLen > 0U)
            {
                comando[comandoLen] = '\0';
                comandoLen = 0;
                ExecutarComando(comando);
                return;                      // um comando por volta do loop
            }
        }
        else if (comandoLen < (COMMAND_SIZE - 1U))
        {
            if (b != ' ')
                comando[comandoLen++] = (char)toupper(b);
        }
        else
        {
            comandoGrandeDemais = 1;
        }
    }
}
