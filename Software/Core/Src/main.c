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
#include "adc.h"
#include "cordic.h"
#include "dac.h"
#include "dma.h"
#include "fdcan.h"
#include "hrtim.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "user_driver.h"
#include "current.h"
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
/* ================= minimal interrupt chain (no control algorithm) =============
 * ADC1+ADC2 (dual regular simultaneous, 2 conversions each) -> DMA1_Channel1
 *   DMA moves one 32-bit word per conversion from ADC12_COMMON->CDR:
 *     [15:0] = ADC1 result, [31:16] = ADC2 result
 * ADC3 (independent, 2 conversions) -> DMA1_Channel2  (this one has the NVIC line)
 * Both are triggered by HRTIM ADC trigger 1, so every trigger produces one
 * complete set of six phase samples (voltage + current).
 *
 * Two measurement windows for the logic analyzer (both pins are push-pull
 * outputs created by MX_GPIO_Init):
 *   PB5 : 50 kHz fast loop  (one pulse per HRTIM trigger)   <- moved from PD7
 *   PD7 : slow loop         (one pulse per TIM1 update interrupt)
 * The actual computation is replaced by a tunable busy-wait Dummy_Delay().
 * -------------------------------------------------------------------------- */
#include "tim.h"                       /* htim1 */

#define SLOW_PIN        GPIO_PIN_7     /* PD7: slow-loop window */
#define SLOW_PORT       GPIOD

volatile uint32_t g_slow_count = 0u;    /* TIM1 ticks */
volatile uint32_t g_main_loops = 0u;    /* main-loop heartbeat */

/* DMA targets for fast-loop ADC transfers are defined in Control/user_driver.c:
 * g_dma_adc12_buf[2] (32-bit CDR words) and g_dma_adc3_buf[2] (16-bit). */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Slow-loop IRQ: TIM1 update. (Fast-loop 50 kHz IRQ is in Control/user_driver.c.) */
void TIM1_UP_TIM16_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim1);
}

/* Slow loop: TIM1 update interrupt -> PD7 timing window */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM1)
  {
    SLOW_PORT->BSRR = SLOW_PIN;                     /* PD7 high */
    SLOW_PORT->BSRR = (uint32_t)SLOW_PIN << 16u;     /* PD7 low  */
    g_slow_count++;
  }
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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_ADC3_Init();
  MX_HRTIM1_Init();
  MX_FDCAN1_Init();
  MX_USART2_UART_Init();
  MX_ADC4_Init();
  MX_ADC5_Init();
  MX_USART3_UART_Init();
  MX_TIM1_Init();
  MX_DAC1_Init();
  MX_TIM2_Init();
  MX_I2C1_Init();
  MX_CORDIC_Init();
  /* USER CODE BEGIN 2 */
  /* Register the upper-layer current loop into the low-level DMA fast ISR
   * BEFORE HRTIM counters / ADC conversions can trigger. */
  user_driver_set_fast_handler(CurrentLoop_Step, NULL);

  /* ---- HRTIM: preload initial symmetric CMP1/CMP2 (50% duty) for A/E/F before
   * starting counters. CubeMX leaves CMP2 at reset value 0xFFEF (65519) which is
   * larger than Period (54400), so we must overwrite CMP1/CMP2 first. ---- */
  PWM_SetDuty_3Ph(PWM_SAFE_DUTY, PWM_SAFE_DUTY, PWM_SAFE_DUTY);

  /* Force preload -> active transfer (Period + CMP1/2 + ADC trigger 1 are all
   * double buffered and only become active after an update event). */
  if (HAL_HRTIM_SoftwareUpdate(&hhrtim1, HRTIM_TIMERUPDATE_MASTER |
                               HRTIM_TIMERUPDATE_A | HRTIM_TIMERUPDATE_E |
                               HRTIM_TIMERUPDATE_F) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_HRTIM_WaveformCountStart(&hhrtim1,
                                   HRTIM_TIMERID_MASTER | HRTIM_TIMERID_TIMER_A |
                                   HRTIM_TIMERID_TIMER_E | HRTIM_TIMERID_TIMER_F) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_HRTIM_WaveformOutputStart(&hhrtim1,
                                    HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2 |
                                    HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2 |
                                    HRTIM_OUTPUT_TF1 | HRTIM_OUTPUT_TF2) != HAL_OK)
  {
    Error_Handler();
  }

  /* With deadtime insertion enabled, force Tx1 low once so Tx1/Tx2 start in a
   * clean complementary state before the CMP1/CMP2 set/reset events run. */
  (void)HAL_HRTIM_WaveformSetOutputLevel(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A,
                                         HRTIM_OUTPUT_TA1, 0u);
  (void)HAL_HRTIM_WaveformSetOutputLevel(&hhrtim1, HRTIM_TIMERINDEX_TIMER_E,
                                         HRTIM_OUTPUT_TE1, 0u);
  (void)HAL_HRTIM_WaveformSetOutputLevel(&hhrtim1, HRTIM_TIMERINDEX_TIMER_F,
                                         HRTIM_OUTPUT_TF1, 0u);

  /* ---- TIM1: slow-loop interrupt source.
   * Use HAL_TIM_Base_Start_IT() (sets DIER.UIE = update interrupt); the PWM
   * variant would raise the CC interrupt instead of the update one.
   * The TIM1 update NVIC line is now generated by CubeMX in tim.c, so nothing
   * is configured here.
   * NOTE: Prescaler=9 / Period=17999 with a 170 MHz timer clock = 944 Hz.
   * For exactly 1 kHz use Period=16999 (Prescaler=9).                   ---- */
  if (HAL_TIM_Base_Start_IT(&htim1) != HAL_OK)
  {
    Error_Handler();
  }

  /* ---- ADC: calibrate (differential channels) then start both DMA chains ---- */
  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_DIFFERENTIAL_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_DIFFERENTIAL_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ADCEx_MultiModeStart_DMA(&hadc1, g_dma_adc12_buf, 2u) != HAL_OK)   /* ADC1 + ADC2 */
  {
    Error_Handler();
  }
  if (HAL_ADC_Start_DMA(&hadc3, (uint32_t *)g_dma_adc3_buf, 2u) != HAL_OK)   /* ADC3        */
  {
    Error_Handler();
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    g_main_loops++;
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
