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

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define MUX_2_Pin GPIO_PIN_0
#define MUX_2_GPIO_Port GPIOA
#define MUX_3_Pin GPIO_PIN_1
#define MUX_3_GPIO_Port GPIOA
#define MUX_0_Pin GPIO_PIN_2
#define MUX_0_GPIO_Port GPIOA
#define MUX_1_Pin GPIO_PIN_3
#define MUX_1_GPIO_Port GPIOA
#define MUX_COM_Pin GPIO_PIN_4
#define MUX_COM_GPIO_Port GPIOA
#define VB_SENS_Pin GPIO_PIN_7
#define VB_SENS_GPIO_Port GPIOA
#define BTN4_Pin GPIO_PIN_0
#define BTN4_GPIO_Port GPIOB
#define BTN5_Pin GPIO_PIN_1
#define BTN5_GPIO_Port GPIOB
#define BTN6_Pin GPIO_PIN_2
#define BTN6_GPIO_Port GPIOB
#define LED_BUILTIN_Pin GPIO_PIN_14
#define LED_BUILTIN_GPIO_Port GPIOB
#define BUZZER_Pin GPIO_PIN_15
#define BUZZER_GPIO_Port GPIOB
#define MOTOR_1A_Pin GPIO_PIN_8
#define MOTOR_1A_GPIO_Port GPIOA
#define MOTOR_1B_Pin GPIO_PIN_9
#define MOTOR_1B_GPIO_Port GPIOA
#define MOTOR_2B_Pin GPIO_PIN_10
#define MOTOR_2B_GPIO_Port GPIOA
#define MOTOR_2A_Pin GPIO_PIN_11
#define MOTOR_2A_GPIO_Port GPIOA
#define BTN1_Pin GPIO_PIN_4
#define BTN1_GPIO_Port GPIOB
#define BTN2_Pin GPIO_PIN_5
#define BTN2_GPIO_Port GPIOB
#define BTN3_Pin GPIO_PIN_6
#define BTN3_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
