/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.h
 * @brief          : Header for main.c file.
 *                   This file contains the common defines of the application.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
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

#include "stm32l1xx_ll_adc.h"
#include "stm32l1xx_ll_bus.h"
#include "stm32l1xx_ll_cortex.h"
#include "stm32l1xx_ll_dma.h"
#include "stm32l1xx_ll_exti.h"
#include "stm32l1xx_ll_gpio.h"
#include "stm32l1xx_ll_pwr.h"
#include "stm32l1xx_ll_rcc.h"
#include "stm32l1xx_ll_system.h"
#include "stm32l1xx_ll_tim.h"
#include "stm32l1xx_ll_usart.h"
#include "stm32l1xx_ll_utils.h"

#if defined(USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif /* USE_FULL_ASSERT */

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
#define MUX_BIT0_Pin LL_GPIO_PIN_0
#define MUX_BIT0_GPIO_Port GPIOH
#define MUX_BIT1_Pin LL_GPIO_PIN_1
#define MUX_BIT1_GPIO_Port GPIOH
#define MUX_INH_Pin LL_GPIO_PIN_2
#define MUX_INH_GPIO_Port GPIOC
#define ADC_BAT_Pin LL_GPIO_PIN_1
#define ADC_BAT_GPIO_Port GPIOA
#define NTC_IN_1_Pin LL_GPIO_PIN_4
#define NTC_IN_1_GPIO_Port GPIOA
#define NTC_IN_2_Pin LL_GPIO_PIN_13
#define NTC_IN_2_GPIO_Port GPIOB
#define LED_BUILTIN_Pin LL_GPIO_PIN_5
#define LED_BUILTIN_GPIO_Port GPIOA
#define TIM_DEBUG_Pin LL_GPIO_PIN_7
#define TIM_DEBUG_GPIO_Port GPIOA
#define LED_BUILTIN_Pin LL_GPIO_PIN_5
#define LED_BUILTIN_GPIO_Port GPIOA
#define Current_IN_Pin LL_GPIO_PIN_5
#define Current_IN_GPIO_Port GPIOC
#define RS485_DE_Pin LL_GPIO_PIN_7
#define RS485_DE_GPIO_Port GPIOC
#define G_CHG_Pin LL_GPIO_PIN_14
#define G_CHG_GPIO_Port GPIOC
#define G_DSG_Pin LL_GPIO_PIN_8
#define G_DSG_GPIO_Port GPIOA

#ifndef NVIC_PRIORITYGROUP_0
#define NVIC_PRIORITYGROUP_0                                                   \
  ((uint32_t)0x00000007) /*!< 0 bit  for pre-emption priority,                 \
                              4 bits for subpriority */
#define NVIC_PRIORITYGROUP_1                                                   \
  ((uint32_t)0x00000006) /*!< 1 bit  for pre-emption priority,                 \
                              3 bits for subpriority */
#define NVIC_PRIORITYGROUP_2                                                   \
  ((uint32_t)0x00000005) /*!< 2 bits for pre-emption priority,                 \
                              2 bits for subpriority */
#define NVIC_PRIORITYGROUP_3                                                   \
  ((uint32_t)0x00000004) /*!< 3 bits for pre-emption priority,                 \
                              1 bit  for subpriority */
#define NVIC_PRIORITYGROUP_4                                                   \
  ((uint32_t)0x00000003) /*!< 4 bits for pre-emption priority,                 \
                              0 bit  for subpriority */
#endif

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
