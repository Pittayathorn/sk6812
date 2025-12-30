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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "sk6812.h"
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
TIM_HandleTypeDef htim3;
DMA_HandleTypeDef hdma_tim3_ch1;

/* USER CODE BEGIN PV */
extern TIM_HandleTypeDef htim3;

// Animation state
typedef enum {
    ANIM_STATIC,
    ANIM_RAINBOW,
    ANIM_CHASE,
    ANIM_BREATHE,
    ANIM_FADE
} AnimationType;

static AnimationType current_animation = ANIM_STATIC;
static uint8_t anim_frame = 0;
static uint32_t last_update = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM3)
    {
        SK6812_DMACompleteCallback();
    }
}

// ============================================
// Example Functions
// ============================================

// Basic usage examples
void Example_BasicColors(void)
{
    // Set individual pixels
    SK6812_SetPixel(0, SK6812_RED);
    SK6812_SetPixel(1, SK6812_GREEN);
    SK6812_SetPixel(2, SK6812_BLUE);
    SK6812_SetPixel(3, SK6812_WHITE);      // Pure white LED
    SK6812_SetPixel(4, SK6812_WARM_WHITE); // Warm white

    // Set with individual values (R, G, B, W)
    SK6812_SetPixelRGBW(5, 255, 128, 0, 0);    // Orange
    SK6812_SetPixelRGBW(6, 128, 0, 128, 50);   // Purple with some white
    SK6812_SetPixelRGBW(7, 0, 0, 0, 255);      // Pure white LED only

    // Update LEDs
    SK6812_UpdateBlocking();
}

// Fill all LEDs with one color
void Example_FillColor(SK6812_Color_t color)
{
    SK6812_SetAll(color);
    SK6812_UpdateBlocking();
}

// Knight Rider / KITT effect
void Example_KnightRider(void)
{
    static int16_t position = 0;
    static int8_t direction = 1;

    SK6812_Clear();

    // Main bright pixel
    SK6812_SetPixel(position, SK6812_RED);

    // Trailing fade
    if (position - direction >= 0 && position - direction < SK6812_NUM_LEDS)
    {
        SK6812_SetPixelRGBW(position - direction, 80, 0, 0, 0);
    }
    if (position - 2*direction >= 0 && position - 2*direction < SK6812_NUM_LEDS)
    {
        SK6812_SetPixelRGBW(position - 2*direction, 20, 0, 0, 0);
    }

    SK6812_UpdateBlocking();

    // Move position
    position += direction;
    if (position >= SK6812_NUM_LEDS - 1 || position <= 0)
    {
        direction = -direction;
    }
}

// Color wipe effect
void Example_ColorWipe(SK6812_Color_t color, uint16_t delay_ms)
{
    for (uint16_t i = 0; i < SK6812_NUM_LEDS; i++)
    {
        SK6812_SetPixel(i, color);
        SK6812_UpdateBlocking();
        HAL_Delay(delay_ms);
    }
}

// Sparkle effect
void Example_Sparkle(SK6812_Color_t base_color, SK6812_Color_t sparkle_color)
{
    // Set base color
    SK6812_SetAll(base_color);

    // Random sparkle
    uint16_t sparkle_pos = HAL_GetTick() % SK6812_NUM_LEDS;
    SK6812_SetPixel(sparkle_pos, sparkle_color);

    SK6812_UpdateBlocking();
}

// Fire effect
void Example_Fire(void)
{
    static uint8_t heat[SK6812_NUM_LEDS];

    // Cool down
    for (uint16_t i = 0; i < SK6812_NUM_LEDS; i++)
    {
        uint8_t cooldown = (HAL_GetTick() + i * 7) % 20;
        if (cooldown > heat[i])
            heat[i] = 0;
        else
            heat[i] -= cooldown;
    }

    // Heat rises
    for (uint16_t i = SK6812_NUM_LEDS - 1; i >= 2; i--)
    {
        heat[i] = (heat[i-1] + heat[i-2] + heat[i-2]) / 3;
    }

    // Random spark at base
    if ((HAL_GetTick() % 10) < 3)
    {
        uint8_t pos = HAL_GetTick() % 3;
        heat[pos] = heat[pos] + 160 + (HAL_GetTick() % 96);
        if (heat[pos] > 255) heat[pos] = 255;
    }

    // Convert heat to color
    for (uint16_t i = 0; i < SK6812_NUM_LEDS; i++)
    {
        uint8_t h = heat[i];
        SK6812_Color_t color;

        if (h < 85)
        {
            color = (SK6812_Color_t){0, h * 3, 0, 0};
        }
        else if (h < 170)
        {
            color = (SK6812_Color_t){0, 255, (h - 85) * 3, 0};
        }
        else
        {
            color = (SK6812_Color_t){0, 255, 255, (h - 170) * 3};
        }

        SK6812_SetPixel(i, color);
    }

    SK6812_UpdateBlocking();
}

// ============================================
// Animation Loop
// ============================================

void Animation_Update(void)
{
    uint32_t now = HAL_GetTick();

    // Update every 30ms (~33 FPS)
    if (now - last_update < 30) return;
    last_update = now;

    switch (current_animation)
    {
        case ANIM_RAINBOW:
            SK6812_Rainbow(anim_frame);
            SK6812_Update();
            anim_frame += 2;
            break;

        case ANIM_CHASE:
            SK6812_TheaterChase(SK6812_CYAN, anim_frame);
            SK6812_Update();
            anim_frame++;
            if (anim_frame >= 3) anim_frame = 0;
            break;

        case ANIM_BREATHE:
            SK6812_Breathe(SK6812_BLUE, anim_frame);
            SK6812_Update();
            anim_frame += 2;
            break;

        case ANIM_FADE:
            Example_Fire();
            break;

        case ANIM_STATIC:
        default:
            // No animation update needed
            break;
    }
}

void Animation_SetMode(AnimationType mode)
{
    current_animation = mode;
    anim_frame = 0;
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
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  SK6812_Init(&htim3, TIM_CHANNEL_1);

      // Demo: Show startup colors
      Example_ColorWipe(SK6812_RED, 50);
      Example_ColorWipe(SK6812_GREEN, 50);
      Example_ColorWipe(SK6812_BLUE, 50);
      Example_ColorWipe(SK6812_WHITE, 50);
      Example_ColorWipe(SK6812_WARM_WHITE, 50);

      HAL_Delay(500);

      // Set rainbow animation
      Animation_SetMode(ANIM_RAINBOW);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
//	  Animation_Update();
	  Example_FillColor(SK6812_WHITE);
//	  Example_ColorWipe(SK6812_WHITE, 255);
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV6;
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

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 212;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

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
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
