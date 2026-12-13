/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
/* Funções do sistema (definidas em main.c), usadas pela comunicação USB */
const char *Sistema_EstadoTexto(void);
uint8_t     Sistema_Armar(void);          // 1 = armou, 0 = já estava armado/disparado
uint8_t     Sistema_Desarmar(void);       // 1 = desarmou, 0 = já estava desarmado
void        Sistema_AtualizarTela(void);  // redesenha o LCD

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define SEN_PORTA_Pin GPIO_PIN_0
#define SEN_PORTA_GPIO_Port GPIOA
#define SEN_PORTA_EXTI_IRQn EXTI0_IRQn
#define SEN_JANELA_Pin GPIO_PIN_1
#define SEN_JANELA_GPIO_Port GPIOA
#define SEN_JANELA_EXTI_IRQn EXTI1_IRQn
#define ROW_1_Pin GPIO_PIN_4
#define ROW_1_GPIO_Port GPIOA
#define ROW_2_Pin GPIO_PIN_5
#define ROW_2_GPIO_Port GPIOA
#define ROW_3_Pin GPIO_PIN_6
#define ROW_3_GPIO_Port GPIOA
#define ROW_4_Pin GPIO_PIN_7
#define ROW_4_GPIO_Port GPIOA
#define BUZZER_Pin GPIO_PIN_0
#define BUZZER_GPIO_Port GPIOB
#define LED_VERDE_Pin GPIO_PIN_1
#define LED_VERDE_GPIO_Port GPIOB
#define LED_VERMELHO_Pin GPIO_PIN_10
#define LED_VERMELHO_GPIO_Port GPIOB
#define COLUMN_1_Pin GPIO_PIN_12
#define COLUMN_1_GPIO_Port GPIOB
#define COLUMN_2_Pin GPIO_PIN_13
#define COLUMN_2_GPIO_Port GPIOB
#define COLUMN_3_Pin GPIO_PIN_14
#define COLUMN_3_GPIO_Port GPIOB
#define COLUMN_4_Pin GPIO_PIN_15
#define COLUMN_4_GPIO_Port GPIOB
#define PIR_Pin GPIO_PIN_8
#define PIR_GPIO_Port GPIOB
#define PIR_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
