/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "bms.h"
#include "gpio.h"
#include "stm32l152xe.h"
#include "stm32l1xx_ll_gpio.h"
#include "stm32l1xx_ll_utils.h"
#include "tim.h"
#include "usart.h"
#include "utils.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bms.h"
#include "modbus.h"
#include <stdint.h>
#include <stdio.h>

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

/* USER CODE BEGIN PV */
BMS_handle_t bms;
extern BMS_input_t *MODBUS_in;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

  /* USER CODE BEGIN 1 */
  BMS_output_t MODBUS_out = {0};
  uint32_t last_update = 0;

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_COMP);
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* System interrupt init*/
  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn,
                   NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 15, 0));

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  /* USER CODE BEGIN 2 */
  BMS_init(&bms);
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_ADC_Init();
  LL_SYSTICK_EnableIT();
  MODBUS_init();
  BMS_copy_conf_to_modbus(&bms, MODBUS_in);

  LL_GPIO_ResetOutputPin(MUX_INH_GPIO_Port, MUX_INH_Pin);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  MODBUS_out.bms_id = 1;
  MODBUS_in->mosfet_control = BMS_STATE_OFF;

  UART_Send_String(USART2, "Starting main loop\r\n");

  while (1) {
    eMBPoll();
    BMS_manage_faults(&bms);

    // This is just used to relax the MCU a little
    if ((util_get_sys_time() - last_update) >= 10) {
      last_update = util_get_sys_time();
      BMS_update(&bms);

      MODBUS_out.current_mA = BMS_get_pack_current_mA(&bms);
      MODBUS_out.soc = BMS_get_soc(&bms);

      for (int i = 0; i < 4; i++)
        MODBUS_out.cell_voltage_mV[i] = BMS_get_cell_voltage_mV(&bms, i);
      for (int i = 0; i < 2; i++)
        MODBUS_out.cell_temperature_x100_c[i] =
            BMS_get_cell_temperature_c(&bms, i);

      // Only for testing
      if (UTIL_FLAG_IS_SET(bms.flags, BMS_FLAG_OVERCURRENT)) {
        MODBUS_out.cell_temperature_x100_c[0] = 3000;
      }

      MODBUS_out.flags = bms.flags;
      MODBUS_set_output_buffer(&MODBUS_out);

      switch (MODBUS_in->mosfet_control) {
      case BMS_STATE_RESET:
        BMS_reset_faults(&bms);
        BMS_mode_set_off(&bms);
        break;

      case BMS_STATE_OFF:
        BMS_mode_set_off(&bms);
        break;

      case BMS_STATE_CHARGE:
        BMS_mode_set_charge(
            &bms); // HARDWARE MISTAKE Pin already reserved, wont work
        break;

      case BMS_STATE_DISCHARGE:
        BMS_mode_set_discharge(&bms);
        break;

      default:
        BMS_mode_set_off(&bms);
        break;
      }

      BMS_copy_conf_from_modbus(&bms, MODBUS_in);
    }
    /* USER CODE END WHILE */
  }

  /* USER CODE BEGIN 3 */
}
/* USER CODE END 3 */

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {

  LL_FLASH_Enable64bitAccess();

  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
  while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_0) {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  while (LL_PWR_IsActiveFlag_VOS() != 0) {
  }
  LL_RCC_HSI_Enable();

  /* Wait till HSI is ready */
  while (LL_RCC_HSI_IsReady() != 1) {
  }
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);

  /* Wait till System clock is ready */
  while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI) {
  }

  LL_Init1msTick(16000000);

  LL_SetSystemCoreClock(16000000);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state
   */
  __disable_irq();
  while (1) {
    LL_GPIO_TogglePin(LED_BUILTIN_GPIO_Port, LED_BUILTIN_Pin);
    LL_mDelay(100);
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
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n",
     file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
