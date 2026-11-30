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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define USER_IO_PC13_Pin GPIO_PIN_13
#define USER_IO_PC13_GPIO_Port GPIOC
#define MOTOR_PWM1_Pin GPIO_PIN_0
#define MOTOR_PWM1_GPIO_Port GPIOA
#define MOTOR_PWM2_Pin GPIO_PIN_1
#define MOTOR_PWM2_GPIO_Port GPIOA
#define DBG_UART_TX_Pin GPIO_PIN_2
#define DBG_UART_TX_GPIO_Port GPIOA
#define DBG_UART_RX_Pin GPIO_PIN_3
#define DBG_UART_RX_GPIO_Port GPIOA
#define NTC_ADC_Pin GPIO_PIN_4
#define NTC_ADC_GPIO_Port GPIOA
#define POT_ADC_Pin GPIO_PIN_5
#define POT_ADC_GPIO_Port GPIOA
#define RGB_BLUE_Pin GPIO_PIN_6
#define RGB_BLUE_GPIO_Port GPIOA
#define RGB_GREEN_Pin GPIO_PIN_7
#define RGB_GREEN_GPIO_Port GPIOA
#define RGB_RED_Pin GPIO_PIN_0
#define RGB_RED_GPIO_Port GPIOB
#define USER_IO_PB1_Pin GPIO_PIN_1
#define USER_IO_PB1_GPIO_Port GPIOB
#define BOOT1_Pin GPIO_PIN_2
#define BOOT1_GPIO_Port GPIOB
#define BT_UART_TX_Pin GPIO_PIN_10
#define BT_UART_TX_GPIO_Port GPIOB
#define BT_UART_RX_Pin GPIO_PIN_11
#define BT_UART_RX_GPIO_Port GPIOB
#define KEY1_Pin GPIO_PIN_12
#define KEY1_GPIO_Port GPIOB
#define KEY2_Pin GPIO_PIN_13
#define KEY2_GPIO_Port GPIOB
#define TRACK_Pin GPIO_PIN_14
#define TRACK_GPIO_Port GPIOB
#define ENC_BTN_Pin GPIO_PIN_15
#define ENC_BTN_GPIO_Port GPIOB
#define ENC_A_Pin GPIO_PIN_8
#define ENC_A_GPIO_Port GPIOA
#define ENC_A_EXTI_IRQn EXTI9_5_IRQn
#define ENC_B_Pin GPIO_PIN_9
#define ENC_B_GPIO_Port GPIOA
#define ENC_B_EXTI_IRQn EXTI9_5_IRQn
#define SONAR_ECHO_Pin GPIO_PIN_10
#define SONAR_ECHO_GPIO_Port GPIOA
#define SONAR_ECHO_EXTI_IRQn EXTI15_10_IRQn
#define SONAR_TRIG_Pin GPIO_PIN_11
#define SONAR_TRIG_GPIO_Port GPIOA
#define USER_IO_PA12_Pin GPIO_PIN_12
#define USER_IO_PA12_GPIO_Port GPIOA
#define SWDIO_Pin GPIO_PIN_13
#define SWDIO_GPIO_Port GPIOA
#define SWCLK_Pin GPIO_PIN_14
#define SWCLK_GPIO_Port GPIOA
#define USER_IO_PA15_Pin GPIO_PIN_15
#define USER_IO_PA15_GPIO_Port GPIOA
#define USER_IO_PB3_Pin GPIO_PIN_3
#define USER_IO_PB3_GPIO_Port GPIOB
#define WS2812_DATA_Pin GPIO_PIN_4
#define WS2812_DATA_GPIO_Port GPIOB
#define RELAY_CTRL_Pin GPIO_PIN_5
#define RELAY_CTRL_GPIO_Port GPIOB
#define I2C1_SCL_Pin GPIO_PIN_6
#define I2C1_SCL_GPIO_Port GPIOB
#define I2C1_SDA_Pin GPIO_PIN_7
#define I2C1_SDA_GPIO_Port GPIOB
#define SERVO_PWM_Pin GPIO_PIN_8
#define SERVO_PWM_GPIO_Port GPIOB
#define BUZZER_Pin GPIO_PIN_9
#define BUZZER_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
