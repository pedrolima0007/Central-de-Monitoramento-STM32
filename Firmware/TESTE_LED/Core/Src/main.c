/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "keypad.h"
#include "lcd.h"
#include "sensors.h"
#include "alarm.h"
#include "password.h"
#include "clock.h"
#include "usb_serial.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */
volatile uint32_t segundos = 0;
volatile char ultimaTecla = '\0';
volatile uint8_t i2cDevicesFound = 0;
volatile uint8_t i2cAddresses[10];
char horaAtual[9] = "00:00:00";   // para ver a hora no Live Expressions
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* ---------------- Máquina de estados simples ---------------- */
typedef enum
{
    ESTADO_DESARMADO,
    ESTADO_ARMADO,
    ESTADO_DISPARADO
} EstadoSistema;

#define MAX_TENTATIVAS   3       // erros seguidos que disparam o alarme
#define TEMPO_MENSAGEM   1500    // ms que a mensagem "SENHA ERRADA" fica na tela

/* Ajuste aqui se a lógica do sensor estiver invertida no seu hardware */
#define PORTA_ABERTA(s)   ((s).door   == 1)
#define JANELA_ABERTA(s)  ((s).window == 1)
#define MOVIMENTO(s)      ((s).pir    == 1)

static EstadoSistema estado = ESTADO_DESARMADO;
static uint8_t  tentativasErradas = 0;
static uint8_t  lcdOk = 0;
static uint32_t mensagemAte = 0;          // 0 = sem mensagem temporária na tela

/* Menu de troca de senha (tecla D) */
typedef enum
{
    MENU_NENHUM,
    MENU_SENHA_ATUAL,      // pede a senha atual
    MENU_SENHA_NOVA,       // pede a senha nova
    MENU_SENHA_CONFIRMA    // pede a senha nova de novo
} MenuSenha;

#define TEMPO_MENU  30000          // ms sem apertar nada para sair do menu sozinho

static MenuSenha menu = MENU_NENHUM;
static char      novaSenha[PASSWORD_MAX_LEN + 1];
static uint32_t  ultimaTeclaMenu = 0;
static char     motivoDisparo[17] = "!! DISPARADO !! ";

/* Escreve 16 caracteres numa linha (completa com espaços) */
static void LCD_Linha(uint8_t linha, const char *texto)
{
    char buf[17];
    uint8_t i = 0;

    if (!lcdOk) return;

    while (i < 16 && texto[i] != '\0') { buf[i] = texto[i]; i++; }
    while (i < 16) { buf[i] = ' '; i++; }
    buf[16] = '\0';

    LCD_SetCursor(linha, 0);
    LCD_Print(buf);
}

/* Linha 1, colunas 11 a 15: hora no formato HH:MM */
static void Tela_Hora(void)
{
    char hhmm[6];

    if (!lcdOk) return;
    if (estado == ESTADO_DISPARADO) return;   // a linha mostra o motivo do disparo
    if (mensagemAte != 0) return;             // "SENHA ERRADA!" ocupa a linha
    if (menu != MENU_NENHUM) return;          // no menu a linha mostra a pergunta

    Clock_FormatShort(hhmm);
    LCD_SetCursor(0, 11);
    LCD_Print(hhmm);
}

/* Linha 1: estado atual + hora (ou a pergunta do menu de senha) */
static void Tela_Estado(void)
{
    if (menu == MENU_SENHA_ATUAL)    { LCD_Linha(0, "SENHA ATUAL:");    return; }
    if (menu == MENU_SENHA_NOVA)     { LCD_Linha(0, "NOVA SENHA:");     return; }
    if (menu == MENU_SENHA_CONFIRMA) { LCD_Linha(0, "CONFIRME SENHA:"); return; }

    switch (estado)
    {
        case ESTADO_DESARMADO: LCD_Linha(0, "DESARMADO");  break;
        case ESTADO_ARMADO:    LCD_Linha(0, "ARMADO");     break;
        case ESTADO_DISPARADO: LCD_Linha(0, motivoDisparo); break;
    }
    Tela_Hora();
}

/* Linha 2: "Senha:****" com um * para cada dígito digitado */
static void Tela_Senha(void)
{
    char buf[17] = "Senha:";
    uint8_t n = Password_GetLength();
    uint8_t i;

    for (i = 0; i < n && (6 + i) < 16; i++)
        buf[6 + i] = '*';
    buf[6 + i] = '\0';

    LCD_Linha(1, buf);
}

static void MudarEstado(EstadoSistema novo)
{
    estado = novo;
    tentativasErradas = 0;
    menu = MENU_NENHUM;                 // qualquer mudança de estado fecha o menu
    Password_Clear();

    if (novo == ESTADO_DESARMADO)      Alarm_SetDisarmed();
    else if (novo == ESTADO_ARMADO)    Alarm_SetArmed();
    else                               Alarm_SetTriggered();

    /* Avisa o computador (sem PC conectado, a mensagem é descartada) */
    if (novo == ESTADO_DESARMADO)      USBSerial_SendEvent("DESARMADO");
    else if (novo == ESTADO_ARMADO)    USBSerial_SendEvent("ARMADO");

    Tela_Estado();
    Tela_Senha();
}

static void Disparar(const char *motivo)
{
    uint8_t i = 0;
    while (i < 16 && motivo[i] != '\0') { motivoDisparo[i] = motivo[i]; i++; }
    while (i < 16) { motivoDisparo[i] = ' '; i++; }
    motivoDisparo[16] = '\0';

    MudarEstado(ESTADO_DISPARADO);

    char ev[40];
    snprintf(ev, sizeof(ev), "DISPARO MOTIVO=%s", motivo);
    USBSerial_SendEvent(ev);
}

/* Mostra um aviso na linha 1 por TEMPO_MENSAGEM ms */
static void Mensagem(const char *texto)
{
    LCD_Linha(0, texto);
    mensagemAte = HAL_GetTick() + TEMPO_MENSAGEM;
}

static void SairDoMenu(void)
{
    menu = MENU_NENHUM;
    Password_Clear();
    memset(novaSenha, 0, sizeof(novaSenha));
    Tela_Estado();
    Tela_Senha();
}

/* Teclas dentro do menu de troca de senha:
   dígitos = digitar | '*' = apagar | '#' = confirmar | 'C' = cancelar */
static void TratarTeclaMenu(char key)
{
    ultimaTeclaMenu = HAL_GetTick();

    if (key == 'C')
    {
        SairDoMenu();
        Mensagem("CANCELADO");
        return;
    }
    if (key >= '0' && key <= '9')
    {
        Password_AddDigit(key);
        Tela_Senha();
        return;
    }
    if (key == '*')
    {
        Password_Clear();
        Tela_Senha();
        return;
    }
    if (key != '#')
        return;

    switch (menu)
    {
        case MENU_SENHA_ATUAL:
            if (Password_Check())
            {
                tentativasErradas = 0;
                menu = MENU_SENHA_NOVA;
                Tela_Estado();
                Tela_Senha();
            }
            else
            {
                tentativasErradas++;
                USBSerial_SendEvent("SENHA_ERRADA");

                if (tentativasErradas >= MAX_TENTATIVAS)
                {
                    Disparar("3 SENHAS ERRADAS");   // também fecha o menu
                }
                else
                {
                    Mensagem("SENHA ERRADA!");
                    Tela_Senha();
                }
            }
            break;

        case MENU_SENHA_NOVA:
            if (Password_GetLength() < 4)
            {
                Password_Clear();
                Mensagem("MINIMO 4 DIGITOS");
                Tela_Senha();
            }
            else
            {
                Password_GetEntry(novaSenha);       // guarda e limpa a digitação
                menu = MENU_SENHA_CONFIRMA;
                Tela_Estado();
                Tela_Senha();
            }
            break;

        case MENU_SENHA_CONFIRMA:
        {
            char confirmacao[PASSWORD_MAX_LEN + 1];
            Password_GetEntry(confirmacao);

            if (strcmp(confirmacao, novaSenha) == 0 && Password_Set(novaSenha))
            {
                SairDoMenu();
                Mensagem("SENHA ALTERADA!");
                USBSerial_SendEvent("SENHA_ALTERADA");
            }
            else
            {
                menu = MENU_SENHA_NOVA;             // digita a nova de novo
                Mensagem("NAO CONFERE");
                Tela_Senha();
            }
            break;
        }

        default:
            break;
    }
}

/* Tecla: dígitos = senha, '*' = apagar, '#' = confirmar, 'D' = trocar senha */
static void TratarTecla(char key)
{
    if (menu != MENU_NENHUM)
    {
        TratarTeclaMenu(key);
        return;
    }

    if (key == 'D')
    {
        if (estado == ESTADO_DESARMADO)
        {
            menu = MENU_SENHA_ATUAL;
            ultimaTeclaMenu = HAL_GetTick();
            Password_Clear();
            Tela_Estado();
            Tela_Senha();
        }
        else
        {
            Mensagem("DESARME ANTES");
        }
        return;
    }

    if (key >= '0' && key <= '9')
    {
        Password_AddDigit(key);
        Tela_Senha();
    }
    else if (key == '*')
    {
        Password_Clear();
        Tela_Senha();
    }
    else if (key == '#')
    {
        if (Password_Check())
        {
            /* Senha certa: desarmado -> arma | armado ou disparado -> desarma */
            if (estado == ESTADO_DESARMADO) MudarEstado(ESTADO_ARMADO);
            else                            MudarEstado(ESTADO_DESARMADO);
        }
        else
        {
            tentativasErradas++;

            if (tentativasErradas >= MAX_TENTATIVAS && estado != ESTADO_DISPARADO)
            {
                Disparar("3 SENHAS ERRADAS");
            }
            else
            {
                USBSerial_SendEvent("SENHA_ERRADA");
                LCD_Linha(0, "SENHA ERRADA!");
                Tela_Senha();
                mensagemAte = HAL_GetTick() + TEMPO_MENSAGEM;
            }
        }
    }
}

/* Só dispara se estiver armado */
static void VerificarSensores(void)
{
    SensorStatus s;

    if (estado != ESTADO_ARMADO) return;

    s = Sensors_GetStatus();

    if (PORTA_ABERTA(s))       Disparar("PORTA ABERTA!");
    else if (JANELA_ABERTA(s)) Disparar("JANELA ABERTA!");
    //else if (MOVIMENTO(s))     Disparar("MOVIMENTO!");
}

/* ---------- Funções públicas (usadas pela USB, declaradas no main.h) ---------- */
const char *Sistema_EstadoTexto(void)
{
    switch (estado)
    {
        case ESTADO_DESARMADO: return "DESARMADO";
        case ESTADO_ARMADO:    return "ARMADO";
        default:               return "DISPARADO";
    }
}

uint8_t Sistema_Armar(void)
{
    if (estado != ESTADO_DESARMADO) return 0;
    MudarEstado(ESTADO_ARMADO);
    return 1;
}

uint8_t Sistema_Desarmar(void)
{
    if (estado == ESTADO_DESARMADO) return 0;
    MudarEstado(ESTADO_DESARMADO);
    return 1;
}

void Sistema_AtualizarTela(void)
{
    Tela_Estado();
    Tela_Senha();
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  /* Truque da Blue Pill: segura o D+ (PA12) em 0 por um instante para o
     computador "ver" a placa desconectar e reconectar após cada gravação/reset */
  {
      GPIO_InitTypeDef g = {0};
      __HAL_RCC_GPIOA_CLK_ENABLE();
      g.Pin = GPIO_PIN_12;
      g.Mode = GPIO_MODE_OUTPUT_PP;
      g.Speed = GPIO_SPEED_FREQ_LOW;
      HAL_GPIO_Init(GPIOA, &g);
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET);
      HAL_Delay(20);
  }
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM2_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */
  Clock_Init();                    // acerta a hora antes de ligar o timer
  HAL_TIM_Base_Start_IT(&htim2);   // TIM2: 1 interrupção por segundo
  Keypad_Init();
  Sensors_Init();
  Alarm_Init();
  Password_Init();
  USBSerial_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  for (uint8_t endereco = 1; endereco < 128; endereco++)
  {
      if (HAL_I2C_IsDeviceReady(&hi2c1, endereco << 1, 2, 10) == HAL_OK)
      {
          if (i2cDevicesFound < 10)
          {
              i2cAddresses[i2cDevicesFound] = endereco;
              i2cDevicesFound++;
          }
      }
  }

  if (i2cDevicesFound > 0)
  {
      LCD_Init(&hi2c1, i2cAddresses[0]);
      lcdOk = 1;
  }

  MudarEstado(ESTADO_DESARMADO);   // começa desarmado, mostra a tela inicial

  while (1)
  {
      Sensors_Process();
      Alarm_Process();
      VerificarSensores();
      USBSerial_Process();

      /* Relógio: a cada segundo atualiza a hora no LCD */
      if (Clock_NewSecond())
      {
          Clock_Format(horaAtual);
          Tela_Hora();
      }

      /* Sai do menu de senha se ficar 30 s sem apertar nada */
      if (menu != MENU_NENHUM && (HAL_GetTick() - ultimaTeclaMenu) >= TEMPO_MENU)
      {
          SairDoMenu();
      }

      /* Volta a mostrar o estado depois da mensagem "SENHA ERRADA" */
      if (mensagemAte != 0 && (int32_t)(HAL_GetTick() - mensagemAte) >= 0)
      {
          mensagemAte = 0;
          Tela_Estado();
      }

      /* Teclado a cada 10 ms */
      static uint32_t lastKeypadScan = 0;
      if (HAL_GetTick() - lastKeypadScan >= 10)
      {
          lastKeypadScan = HAL_GetTick();

          char key = Keypad_GetKey();
          if (key != '\0')
          {
              ultimaTecla = key;
              TratarTecla(key);
          }
      }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 7199;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 9999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, ROW_1_Pin|ROW_2_Pin|ROW_3_Pin|ROW_4_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, BUZZER_Pin|LED_VERDE_Pin|LED_VERMELHO_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SEN_PORTA_Pin SEN_JANELA_Pin */
  GPIO_InitStruct.Pin = SEN_PORTA_Pin|SEN_JANELA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : ROW_1_Pin ROW_2_Pin ROW_3_Pin ROW_4_Pin */
  GPIO_InitStruct.Pin = ROW_1_Pin|ROW_2_Pin|ROW_3_Pin|ROW_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : BUZZER_Pin LED_VERDE_Pin LED_VERMELHO_Pin */
  GPIO_InitStruct.Pin = BUZZER_Pin|LED_VERDE_Pin|LED_VERMELHO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : COLUMN_1_Pin COLUMN_2_Pin COLUMN_3_Pin COLUMN_4_Pin */
  GPIO_InitStruct.Pin = COLUMN_1_Pin|COLUMN_2_Pin|COLUMN_3_Pin|COLUMN_4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PIR_Pin */
  GPIO_InitStruct.Pin = PIR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(PIR_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  HAL_NVIC_SetPriority(EXTI1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if (htim->Instance == TIM2)
	{
		segundos++;      // tempo desde que ligou (s)
		Clock_Tick();    // avança o relógio em 1 segundo
	}
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
