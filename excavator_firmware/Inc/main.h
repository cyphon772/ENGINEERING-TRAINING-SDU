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
#define ACTUATOR3_IN1_Pin GPIO_PIN_2
#define ACTUATOR3_IN1_GPIO_Port GPIOE
#define ACTUATOR3_IN2_Pin GPIO_PIN_3
#define ACTUATOR3_IN2_GPIO_Port GPIOE
#define DEBUG_LED_Pin GPIO_PIN_13
#define DEBUG_LED_GPIO_Port GPIOC
#define LEFT_TRACK_IN1_Pin GPIO_PIN_0
#define LEFT_TRACK_IN1_GPIO_Port GPIOC
#define LEFT_TRACK_IN2_Pin GPIO_PIN_1
#define LEFT_TRACK_IN2_GPIO_Port GPIOC
#define RIGHT_TRACK_IN1_Pin GPIO_PIN_2
#define RIGHT_TRACK_IN1_GPIO_Port GPIOC
#define RIGHT_TRACK_IN2_Pin GPIO_PIN_3
#define RIGHT_TRACK_IN2_GPIO_Port GPIOC
#define ENC_LEFT_A_Pin GPIO_PIN_0
#define ENC_LEFT_A_GPIO_Port GPIOA
#define ENC_LEFT_B_Pin GPIO_PIN_1
#define ENC_LEFT_B_GPIO_Port GPIOA
#define LEFT_TRACK_PWM_Pin GPIO_PIN_6
#define LEFT_TRACK_PWM_GPIO_Port GPIOA
#define RIGHT_TRACK_PWM_Pin GPIO_PIN_7
#define RIGHT_TRACK_PWM_GPIO_Port GPIOA
#define TURRET_IN1_Pin GPIO_PIN_4
#define TURRET_IN1_GPIO_Port GPIOC
#define TURRET_IN2_Pin GPIO_PIN_5
#define TURRET_IN2_GPIO_Port GPIOC
#define TURRET_PWM_Pin GPIO_PIN_0
#define TURRET_PWM_GPIO_Port GPIOB
#define ACTUATOR1_PWM_Pin GPIO_PIN_1
#define ACTUATOR1_PWM_GPIO_Port GPIOB
#define ENC_RIGHT_A_Pin GPIO_PIN_9
#define ENC_RIGHT_A_GPIO_Port GPIOE
#define ENC_RIGHT_B_Pin GPIO_PIN_11
#define ENC_RIGHT_B_GPIO_Port GPIOE
#define KEY_SW6_Pin GPIO_PIN_13
#define KEY_SW6_GPIO_Port GPIOE
#define KEY_SW5_Pin GPIO_PIN_14
#define KEY_SW5_GPIO_Port GPIOE
#define KEY_SW4_Pin GPIO_PIN_15
#define KEY_SW4_GPIO_Port GPIOE
#define OLED_SDA_Pin GPIO_PIN_14
#define OLED_SDA_GPIO_Port GPIOB
#define OLED_SCL_Pin GPIO_PIN_15
#define OLED_SCL_GPIO_Port GPIOB
#define ACTUATOR1_IN1_Pin GPIO_PIN_6
#define ACTUATOR1_IN1_GPIO_Port GPIOC
#define ACTUATOR1_IN2_Pin GPIO_PIN_7
#define ACTUATOR1_IN2_GPIO_Port GPIOC
#define PS2_DAT_Pin GPIO_PIN_0
#define PS2_DAT_GPIO_Port GPIOD
#define PS2_CMD_Pin GPIO_PIN_1
#define PS2_CMD_GPIO_Port GPIOD
#define PS2_CS_Pin GPIO_PIN_2
#define PS2_CS_GPIO_Port GPIOD
#define PS2_CLK_Pin GPIO_PIN_3
#define PS2_CLK_GPIO_Port GPIOD
#define ACTUATOR2_PWM_Pin GPIO_PIN_6
#define ACTUATOR2_PWM_GPIO_Port GPIOB
#define ACTUATOR3_PWM_Pin GPIO_PIN_7
#define ACTUATOR3_PWM_GPIO_Port GPIOB
#define ACTUATOR2_IN1_Pin GPIO_PIN_0
#define ACTUATOR2_IN1_GPIO_Port GPIOE
#define ACTUATOR2_IN2_Pin GPIO_PIN_1
#define ACTUATOR2_IN2_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
