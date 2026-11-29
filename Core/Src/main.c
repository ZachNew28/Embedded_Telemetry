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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "mpu6050.h"
#include "v2_cpp_bridge.h"
#include "telemetry_protocol.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IMU_SAMPLE_PERIOD_MS      10U  // 100 Hz
#define TELEMETRY_PERIOD_MS       50U  // 20 Hz
#define LED_PERIOD_MS            500U  // heartbeat
#define STATS_PERIOD_MS        10000U  // Report every 10 seconds

/*
 * System health status flags
 *
 * 0 = Healthy
 * Bits can be combined if multiple faults occur
 */
#define HEALTH_NO_SAMPLE       (1U << 0)
#define HEALTH_IMU_STALE       (1U << 1)
#define HEALTH_I2C_ERROR       (1U << 2)
#define HEALTH_MISSED_DEADLINE (1U << 3)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* Button state */
#define BUTTON_RELEASED                    0U
#define BUTTON_PRESSED                     1U
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

__IO uint32_t BspButtonState = BUTTON_RELEASED;
I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart2;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for imuTask */
osThreadId_t imuTaskHandle;
const osThreadAttr_t imuTask_attributes = {
  .name = "imuTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for telemetryTask */
osThreadId_t telemetryTaskHandle;
const osThreadAttr_t telemetryTask_attributes = {
  .name = "telemetryTask",
  .stack_size = 768 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for healthTask */
osThreadId_t healthTaskHandle;
const osThreadAttr_t healthTask_attributes = {
  .name = "healthTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for imuMutex */
osMutexId_t imuMutexHandle;
const osMutexAttr_t imuMutex_attributes = {
  .name = "imuMutex"
};
/* USER CODE BEGIN PV */
/*
 * Shared IMU state
 * Protected by imuMutexHandle
 */
static MPU6050_Sample latest_imu_sample = {0};

static uint32_t imu_sample_count = 0;
static uint32_t imu_i2c_errors = 0;
static uint8_t imu_sample_valid = 0;

/*
 * Additional shared health state
 * Protected by imuMutexHandle
 */
static uint32_t imu_last_success_tick = 0;
static uint32_t imu_deadline_misses = 0;
static uint32_t imu_health_flags = HEALTH_NO_SAMPLE;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
void StartDefaultTask(void *argument);
void StartImuTask(void *argument);
void StartTelemetryTask(void *argument);
void StartHealthTask(void *argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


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
  MX_USART2_UART_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  const char startup_message[] =
		  "Embedded Telemetry System v0.1\r\n"
		  "STM32F446RE initialized\r\n"
		  "USART communication OK \r\n";

  HAL_UART_Transmit(
		  &huart2,
		  (uint8_t *)startup_message,
		  sizeof(startup_message) - 1,
		  HAL_MAX_DELAY
  );

  if (V2_CppSelfTest())
  {
	  const char msg[] = "V2 C++ integration: PASS\r\n";

	  HAL_UART_Transmit(
			  &huart2,
			  (uint8_t *)msg,
			  sizeof(msg) - 1,
			  HAL_MAX_DELAY
	  );
  }
  else
  {
	  const char msg[] = "V2 C++ integration: FAIL\r\n";

	  HAL_UART_Transmit(
	  		  &huart2,
	  		  (uint8_t *)msg,
	  		  sizeof(msg) - 1,
	  		  HAL_MAX_DELAY
	  );
  }

  if (V2_MPU_Init(&hi2c1) == HAL_OK)
  {
	  const char msg[] = "MPU-6050 initialization SUCCESS\r\n";

	  HAL_UART_Transmit(
	  	  	  &huart2,
	  	  	  (uint8_t *)msg,
	  	  	  sizeof(msg) - 1,
	  	  	  HAL_MAX_DELAY
	  );
  }
  else
  {
	  const char msg[] = "ERROR: MPU-6050 initialization failed\r\n";

	  HAL_UART_Transmit(
	  	  	  &huart2,
	  	  	  (uint8_t *)msg,
	  	  	  sizeof(msg) - 1,
	  	  	  HAL_MAX_DELAY
	  );

	  Error_Handler();
  }

  MPU6050_Sample sample = {0};

  // Timing variables
  uint32_t last_sample_ms = HAL_GetTick();
  uint32_t last_telemetry_ms = HAL_GetTick();
  uint32_t last_led_ms = HAL_GetTick();

  uint32_t sample_count = 0;

  char telemetry_buffer[160];

  // Statistics variables
  uint32_t telemetry_count = 0;
  uint32_t i2c_error_count = 0;

  uint32_t last_stats_ms = HAL_GetTick();

  uint32_t last_stats_sample_count = 0;
  uint32_t last_stats_telemetry_count = 0;
  uint32_t last_stats_i2c_errors = 0;

  char stats_buffer[160];

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  /* Create the mutex(es) */
  /* creation of imuMutex */
  imuMutexHandle = osMutexNew(&imuMutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of imuTask */
  imuTaskHandle = osThreadNew(StartImuTask, NULL, &imuTask_attributes);

  /* creation of telemetryTask */
  telemetryTaskHandle = osThreadNew(StartTelemetryTask, NULL, &telemetryTask_attributes);

  /* creation of healthTask */
  healthTaskHandle = osThreadNew(StartHealthTask, NULL, &healthTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Initialize leds */
  BSP_LED_Init(LED2);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* USER CODE BEGIN BSP */

  /* -- Sample board code to switch on leds ---- */
  BSP_LED_On(LED2);

  /* USER CODE END BSP */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* -- Sample board code for User push-button in interrupt mode ---- */
    if (BspButtonState == BUTTON_PRESSED)
    {
      /* Update button state */
      BspButtonState = BUTTON_RELEASED;
      /* -- Sample board code to toggle leds ---- */
      BSP_LED_Toggle(LED2);
      /* ..... Perform your action ..... */
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    uint32_t now = HAL_GetTick();

    /*
     * IMU acquisition: 100 Hz
     */
    if ((uint32_t)(now - last_sample_ms) >= IMU_SAMPLE_PERIOD_MS)
    {
    	last_sample_ms += IMU_SAMPLE_PERIOD_MS;

    	if (V2_MPU_Read(&sample) == HAL_OK)
    	{
    		sample_count++;
    	}
    	else
    	{
    		i2c_error_count++;
    	}
    }

    /*
     * UART telemetry: 20 Hz
     */
    if ((uint32_t)(now - last_telemetry_ms) >= TELEMETRY_PERIOD_MS)
    {
    	last_telemetry_ms += TELEMETRY_PERIOD_MS;

    	int len = snprintf(
    			telemetry_buffer,
    	    	sizeof(telemetry_buffer),
    	    	"%lu,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f\r\n",
				(unsigned long)sample_count,
    	    	sample.accel_x_g,
    	    	sample.accel_y_g,
				sample.accel_z_g,
				sample.gyro_x_dps,
				sample.gyro_y_dps,
				sample.gyro_z_dps
    	    );

    	 if (len > 0 && len < sizeof(telemetry_buffer))
    	 {
    		 HAL_StatusTypeDef uart_status = HAL_UART_Transmit(
    				 &huart2,
					 (uint8_t *)telemetry_buffer,
					 (uint16_t)len,
					 20
    		 );

    		 if (uart_status == HAL_OK)
    		 {
    			 telemetry_count++;
    		 }
    	 }
    }

    /*
     * LED heartbeat: 2 Hz toggle
     */
    if ((uint32_t)(now - last_led_ms) >= LED_PERIOD_MS)
    {
    	last_led_ms += LED_PERIOD_MS;

    	HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
    }

    /*
     * Performance statistics: every 10 seconds
     */
    uint32_t elapsed_ms = (uint32_t)(now - last_stats_ms);

    if (elapsed_ms >= STATS_PERIOD_MS)
    {
    	// Count activity since previous report
    	uint32_t imu_samples = sample_count - last_stats_sample_count;
    	uint32_t uart_messages = telemetry_count - last_stats_telemetry_count;
    	uint32_t i2c_errors = i2c_error_count - last_stats_i2c_errors;

    	// Convert counts to events per second
    	float imu_hz = (imu_samples * 1000.0f) / elapsed_ms;
    	float uart_hz = (uart_messages * 1000.0f) / elapsed_ms;

    	int len = snprintf(
    			stats_buffer,
				sizeof(stats_buffer),
				"# STATS: IMU=%.1f Hz, UART=%.1f Hz, I2C errors=%lu\r\n",
				imu_hz,
				uart_hz,
				(unsigned long)i2c_errors
    	);

    	if (len > 0 && len < sizeof(stats_buffer))
    	{
    		HAL_UART_Transmit(
    				&huart2,
					(uint8_t *)stats_buffer,
					(uint16_t)len,
					100
    		);
    	}

    	last_stats_ms = HAL_GetTick();
    	last_stats_sample_count = sample_count;
    	last_stats_telemetry_count = telemetry_count;
    	last_stats_i2c_errors = i2c_error_count;
    }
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
	  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);

	  osDelay(500);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartImuTask */
/**
* @brief Function implementing the imuTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartImuTask */
void StartImuTask(void *argument)
{
  /* USER CODE BEGIN StartImuTask */
  MPU6050_Sample local_sample = {0};

  uint32_t next_wake = osKernelGetTickCount();

  for(;;)
  {
    /*
     * Read MPU-6050 at 100 Hz
     *
     * Perform I2C communication without holding the mutex
     */
	  HAL_StatusTypeDef status = V2_MPU_Read(&local_sample);

	  if (osMutexAcquire(imuMutexHandle, osWaitForever) == osOK)
	  {
		  if (status == HAL_OK)
		  {
			  latest_imu_sample = local_sample;

			  imu_sample_count++;
			  imu_sample_valid = 1;

			  imu_last_success_tick = osKernelGetTickCount();
		  }
		  else
		  {
			  imu_i2c_errors++;
		  }

		  osMutexRelease(imuMutexHandle);
	  }

	  /*
	   * Schedule next acquisition
	   * Assumes 1000 Hz kernel tick
	   */
	  next_wake += 10U;

	  if (osDelayUntil(next_wake) != osOK)
	  {
		  if (osMutexAcquire(imuMutexHandle, osWaitForever) == osOK)
		  {
			  imu_deadline_misses++;

			  osMutexRelease(imuMutexHandle);
		  }

		  next_wake = osKernelGetTickCount();
	  }
  }
  /* USER CODE END StartImuTask */
}

/* USER CODE BEGIN Header_StartTelemetryTask */
/**
* @brief Function implementing the telemetryTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTelemetryTask */
void StartTelemetryTask(void *argument)
{
  /* USER CODE BEGIN StartTelemetryTask */
  uint32_t next_wake = osKernelGetTickCount();

  uint32_t sequence = 0;

  uint8_t frame[TELEMETRY_FRAME_SIZE];

  for(;;)
  {
    MPU6050_Sample snapshot = {0};

    uint32_t sample_count = 0;
    uint32_t i2c_errors = 0;
    uint8_t sample_valid = 0;
    uint32_t deadline_misses = 0;
    uint32_t health_flags = HEALTH_NO_SAMPLE;
    uint32_t timestamp_ms = 0;
    uint8_t snapshot_copied = 0;

    /*
     * Copy IMU data while holding the mutex
     */
    if (osMutexAcquire(imuMutexHandle, 5U) == osOK)
    {
    	snapshot = latest_imu_sample;

    	sample_count = imu_sample_count;
    	i2c_errors = imu_i2c_errors;
    	sample_valid = imu_sample_valid;
    	deadline_misses = imu_deadline_misses;
    	health_flags = imu_health_flags;
    	timestamp_ms = imu_last_success_tick;

    	snapshot_copied = 1;

    	osMutexRelease(imuMutexHandle);
    }

    /*
     * Advance the sequence on every scheduled attempt
     * Missing numbers can reveal skipped transmissions
     */
    uint32_t current_sequence = sequence++;

    if (snapshot_copied && sample_valid)
    {
    	uint16_t frame_length = Telemetry_EncodeFrame(
    			frame,
				sizeof(frame),
				current_sequence,
				timestamp_ms,
				sample_count,
				&snapshot,
				i2c_errors,
				deadline_misses,
				health_flags
    	);

    	if (frame_length == TELEMETRY_FRAME_SIZE)
    	{
    		HAL_UART_Transmit(
    				&huart2,
					frame,
					frame_length,
					20
    		);
    	}
    }

    // Transmit at 20 Hz
    next_wake += 50U;

    if (osDelayUntil(next_wake) != osOK)
    {
    	next_wake = osKernelGetTickCount();
    }
  }
  /* USER CODE END StartTelemetryTask */
}

/* USER CODE BEGIN Header_StartHealthTask */
/**
* @brief Function implementing the healthTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartHealthTask */
void StartHealthTask(void *argument)
{
  /* USER CODE BEGIN StartHealthTask */
  uint32_t next_wake = osKernelGetTickCount();

  uint32_t previous_i2c_errors = 0;
  uint32_t previous_deadline_misses = 0;

  for(;;)
  {
	  // Run every 1000 ticks
	  next_wake += 1000U;

	  if (osDelayUntil(next_wake) != osOK)
	  {
		  next_wake = osKernelGetTickCount();
	  }

	  uint32_t now = osKernelGetTickCount();

	  /*
	   * Access shared data using existing mutex
	   * Allow up to 10 ticks to acquire it
	   */
	  if (osMutexAcquire(imuMutexHandle, 10U) == osOK)
	  {
		  uint32_t flags = 0;

		  if (imu_sample_valid == 0)
		  {
			  flags |= HEALTH_NO_SAMPLE;
		  }
		  else if ((uint32_t)(now - imu_last_success_tick) > 100U)
		  {
			  flags |= HEALTH_IMU_STALE;
		  }

		  if (imu_i2c_errors != previous_i2c_errors)
		  {
			  flags |= HEALTH_I2C_ERROR;
		  }

		  if (imu_deadline_misses != previous_deadline_misses)
		  {
			  flags |= HEALTH_MISSED_DEADLINE;
		  }

		  previous_i2c_errors = imu_i2c_errors;
		  previous_deadline_misses = imu_deadline_misses;

		  imu_health_flags = flags;

		  osMutexRelease(imuMutexHandle);
	  }
  }
  /* USER CODE END StartHealthTask */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief EXTI line detection callbacks
  * @param GPIO_Pin: Specifies the pins connected EXTI line
  * @retval None
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if(GPIO_Pin==USER_BUTTON_PIN)
  {
    BspButtonState = BUTTON_PRESSED;
  }
}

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
