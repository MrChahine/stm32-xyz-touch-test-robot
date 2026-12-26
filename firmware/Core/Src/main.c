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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <stepper.h>
#include "stm32h7xx_nucleo.h"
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

COM_InitTypeDef BspCOMInit;

/* USER CODE BEGIN PV */
#define CMD_BUF_SIZE 64
static char cmd_buf[CMD_BUF_SIZE];
static uint8_t cmd_idx = 0;
static uint8_t last_c = 0;
/* COM handle array from BSP */
extern UART_HandleTypeDef hcom_uart[];

static void ProcessCommand(const char *cmd_in);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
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
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Initialize COM1 port (115200, 8 bits (7-bit data + 1 stop bit), no parity */
  BspCOMInit.BaudRate   = 115200;
  BspCOMInit.WordLength = COM_WORDLENGTH_8B;
  BspCOMInit.StopBits   = COM_STOPBITS_1;
  BspCOMInit.Parity     = COM_PARITY_NONE;
  BspCOMInit.HwFlowCtl  = COM_HWCONTROL_NONE;
  if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
  {
    Error_Handler();
  }

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  const char banner[] = "Stepper controller ready @115200 8N1\r\n> ";
  HAL_UART_Transmit(&hcom_uart[COM1],
                    (uint8_t *)banner,
                    sizeof(banner) - 1,
                    HAL_MAX_DELAY);

  while (1)
  {
	  uint8_t c;

	      if (HAL_UART_Receive(&hcom_uart[COM1], &c, 1, HAL_MAX_DELAY) != HAL_OK)
	      {
	        continue;
	      }

	      /* End-of-line handling: accept CR, LF, or CRLF/LFCR */
	      if (c == '\r' || c == '\n')
	      {
	        /* Ignore second char in CRLF / LFCR pair */
	        if ((c == '\n' && last_c == '\r') ||
	            (c == '\r' && last_c == '\n'))
	        {
	          last_c = c;
	          continue;
	        }

	        if (cmd_idx > 0)
	        {
	          cmd_buf[cmd_idx] = '\0';
	          ProcessCommand(cmd_buf);
	          cmd_idx = 0;
	        }

	        const char crlf_prompt[] = "\r\n> ";
	        HAL_UART_Transmit(&hcom_uart[COM1],
	                          (uint8_t *)crlf_prompt,
	                          sizeof(crlf_prompt) - 1,
	                          HAL_MAX_DELAY);
	      }
	      else if (c == 8 || c == 127)  /* Backspace */
	      {
	        if (cmd_idx > 0)
	        {
	          cmd_idx--;
	          const char bs[3] = "\b \b";
	          HAL_UART_Transmit(&hcom_uart[COM1],
	                            (uint8_t *)bs,
	                            sizeof(bs),
	                            HAL_MAX_DELAY);
	        }
	      }
	      else
	      {
	        if (cmd_idx < CMD_BUF_SIZE - 1)
	        {
	          cmd_buf[cmd_idx++] = (char)c;
	          HAL_UART_Transmit(&hcom_uart[COM1],
	                            &c,
	                            1,
	                            HAL_MAX_DELAY);
	        }
	      }

	      last_c = c;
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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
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
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_7|GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LD1_Pin|LD3_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6
                          |GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pins : PE2 PE3 PE4 PE5
                           PE6 */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PF7 PF8 */
  GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pins : LD1_Pin LD3_Pin */
  GPIO_InitStruct.Pin = LD1_Pin|LD3_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PD3 PD4 PD5 PD6
                           PD7 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6
                          |GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static uint8_t ParseXYOnlyNoZ(const char *p, float *x_mm, float *y_mm,
                              uint8_t *hasX, uint8_t *hasY)
{
    *hasX = 0;
    *hasY = 0;
    *x_mm = 0.0f;
    *y_mm = 0.0f;

    /* Reject if Z appears anywhere (we only accelerate pure XY lines) */
    for (const char *t = p; *t; t++) {
        if (*t == 'Z') {
            return 0;
        }
    }

    const char *q = p;

    while (*q != '\0')
    {
        while (*q == ' ') q++;
        if (*q == '\0') break;

        char axis = *q;
        if (axis != 'X' && axis != 'Y') {
            return 0;
        }
        q++; /* skip axis */

        while (*q == ' ') q++;
        if (*q == '\0') return 0;

        if (!isdigit((unsigned char)*q) && *q != '+' && *q != '-') {
            return 0;
        }

        char *endptr = NULL;
        float mm = strtof(q, &endptr);
        if (endptr == q) {
            return 0;
        }

        if (axis == 'X') {
            if (*hasX) return 0;  /* duplicate X -> fallback to old parser */
            *hasX = 1;
            *x_mm = mm;
        } else { /* axis == 'Y' */
            if (*hasY) return 0;  /* duplicate Y -> fallback to old parser */
            *hasY = 1;
            *y_mm = mm;
        }

        q = endptr;
    }

    return (*hasX || *hasY) ? 1 : 0;
}


static void ProcessCommand(const char *cmd_in)
{
    char cmd[CMD_BUF_SIZE];

    /* Make a local, mutable copy of the input line */
    strncpy(cmd, cmd_in, CMD_BUF_SIZE - 1);
    cmd[CMD_BUF_SIZE - 1] = '\0';

    /* Skip leading spaces */
    char *p = cmd;
    while (*p == ' ')
    {
        p++;
    }

    /* Empty line -> nothing to do */
    if (*p == '\0')
    {
        return;
    }

    /* ===== GLOBAL HOME: H -> home X and Y ===== */
    if (strcmp(p, "H") == 0)
    {
        UART_Send("\r\nGLOBAL HOME: X,Y\r\n");

        XY_MoveMM(-x_pos_mm, -y_pos_mm);

        return;
    }

    /* ==========  Y AXIS: Y0 / YH / YP  ========== */

    /* Y0 -> Y origin reset (no move) */
    if (strcmp(p, "Y0") == 0)
    {
        y_pos_mm = 0.0f;
        UART_Send("\r\nY Origin set: Y = 0.0 mm (MIN fixed)\r\n");
        return;
    }

    /* YH -> Y home */
    if (strcmp(p, "YH") == 0)
    {
        float delta = -y_pos_mm;
        UART_Send("\r\nY Going HOME\r\n");
        Y_MoveMM(delta);
        return;
    }

    /* YP -> Y status (show fixed MAX_POS_Y_MM) */
    if (strcmp(p, "YP") == 0)
    {
        char msg[80];

        int pos10   = (int)(y_pos_mm * 10.0f);
        int pos_int = pos10 / 10;
        int pos_dec = abs(pos10 % 10);

        int n = snprintf(msg, sizeof(msg),
                         "\r\nCurrent Y = %d.%01d mm\r\n",
                         pos_int, pos_dec);
        HAL_UART_Transmit(&hcom_uart[COM1],
                          (uint8_t *)msg,
                          n,
                          HAL_MAX_DELAY);

        int max10   = (int)(MAX_POS_Y_MM * 10.0f);
        int max_int = max10 / 10;
        int max_dec = abs(max10 % 10);

        n = snprintf(msg, sizeof(msg),
                     "Y MIN = 0.0 mm, MAX = %d.%01d mm\r\n",
                     max_int, max_dec);
        HAL_UART_Transmit(&hcom_uart[COM1],
                          (uint8_t *)msg,
                          n,
                          HAL_MAX_DELAY);

        return;
    }

    /* ==========  X AXIS: X0 / XH / XP  ========== */

    /* X0 -> X origin reset (no move) */
    if (strcmp(p, "X0") == 0)
    {
        x_pos_mm = 0.0f;
        UART_Send("\r\nX Origin set: X = 0.0 mm (MIN fixed)\r\n");
        return;
    }

    /* XH -> X home */
    if (strcmp(p, "XH") == 0)
    {
        float delta = -x_pos_mm;
        UART_Send("\r\nX Going HOME\r\n");
        X_MoveMM(delta);
        return;
    }

    /* XP -> X status (show fixed MAX_POS_X_MM) */
    if (strcmp(p, "XP") == 0)
    {
        char msg[80];

        int pos10   = (int)(x_pos_mm * 10.0f);
        int pos_int = pos10 / 10;
        int pos_dec = abs(pos10 % 10);

        int n = snprintf(msg, sizeof(msg),
                         "\r\nCurrent X = %d.%01d mm\r\n",
                         pos_int, pos_dec);
        HAL_UART_Transmit(&hcom_uart[COM1],
                          (uint8_t *)msg,
                          n,
                          HAL_MAX_DELAY);

        int max10   = (int)(MAX_POS_X_MM * 10.0f);
        int max_int = max10 / 10;
        int max_dec = abs(max10 % 10);

        n = snprintf(msg, sizeof(msg),
                     "X MIN = 0.0 mm, MAX = %d.%01d mm\r\n",
                     max_int, max_dec);
        HAL_UART_Transmit(&hcom_uart[COM1],
                          (uint8_t *)msg,
                          n,
                          HAL_MAX_DELAY);

        return;
    }

    /* ===== Z AXIS: Z0 / ZH / ZC / ZC5 / ZP ===== */

    /* Z0 -> Z origin reset (no move) */
    if (strcmp(p, "Z0") == 0)
    {
        z_pos_mm = 0.0f;
        UART_Send("\r\nZ Origin reset: Z = 0.0 mm\r\n");
        return;
    }

    /* ZH -> Z home */
    if (strcmp(p, "ZH") == 0)
    {
        float delta = -z_pos_mm;
        UART_Send("\r\nZ Going HOME\r\n");
        Z_MoveMM(delta);
        return;
    }

    /* ZC -> one click */
    if (strcmp(p, "ZC") == 0)
    {
        UART_Send("\r\nZ CLICK\r\n");
        Z_Click();
        return;
    }

    /* ZC5 -> 5 quick clicks */
    if (strcmp(p, "ZC5") == 0)
    {
        UART_Send("\r\nZ 5x CLICK\r\n");
        Z_ClickMulti(5);
        return;
    }

    /* ZP -> print Z */
    if (strcmp(p, "ZP") == 0)
    {
        char msg[64];
        int pos10   = (int)(z_pos_mm * 10.0f);
        int pos_int = pos10 / 10;
        int pos_dec = abs(pos10 % 10);

        int n = snprintf(msg, sizeof(msg),
                         "\r\nCurrent Z = %d.%01d mm\r\n",
                         pos_int, pos_dec);
        HAL_UART_Transmit(&hcom_uart[COM1],
                          (uint8_t *)msg,
                          n,
                          HAL_MAX_DELAY);
        return;
    }

    /* ===== MULTI-AXIS PROGRAM: (X|Y|Z) <mm> SEQUENCE ON ONE LINE ===== */
    /* Examples:
     *   "X 50"              -> move X only
     *   "Y 20"              -> move Y only
     *   "X 50 Y 50"         -> move X then Y
     *   "X 10 Y -5 Z 8"     -> move X, then Y, then Z
     */
    if (p[0] == 'X' || p[0] == 'Y' || p[0] == 'Z')
    {
    	float xmm, ymm;
    	uint8_t hasX, hasY;

    	if (ParseXYOnlyNoZ(p, &xmm, &ymm, &hasX, &hasY) && hasX && hasY) {
    		XY_MoveMM(xmm, ymm);
    	    return;
    	}
        char *q = p;

        while (*q != '\0')
        {
            /* Skip spaces */
            while (*q == ' ')
            {
                q++;
            }

            if (*q == '\0')
            {
                break;
            }

            char axis = *q;
            if (axis != 'X' && axis != 'Y' && axis != 'Z')
            {
                UART_Send("\r\nError: expected X/Y/Z axis\r\n");
                return;
            }

            /* Skip axis letter */
            q++;

            /* Skip spaces before number */
            while (*q == ' ')
            {
                q++;
            }

            if (*q == '\0')
            {
                UART_Send("\r\nError: missing distance after axis\r\n");
                return;
            }

            if (!isdigit((unsigned char)*q) && *q != '+' && *q != '-')
            {
                UART_Send("\r\nError: invalid distance syntax\r\n");
                return;
            }

            /* Parse float distance */
            char *endptr = NULL;
            float mm = strtof(q, &endptr);
            if (endptr == q)
            {
                UART_Send("\r\nError: could not parse distance\r\n");
                return;
            }

            int mm10   = (int)(mm * 10.0f);
            int mm_int = mm10 / 10;
            int mm_dec = abs(mm10 % 10);

            char msg[64];
            int n = snprintf(msg, sizeof(msg),
                             "\r\nParsed move (%c): %d.%01d mm\r\n",
                             axis, mm_int, mm_dec);
            HAL_UART_Transmit(&hcom_uart[COM1],
                              (uint8_t *)msg,
                              n,
                              HAL_MAX_DELAY);

            /* Dispatch to correct axis */
            switch (axis)
            {
            case 'X':
                X_MoveMM(mm);
                break;
            case 'Y':
                Y_MoveMM(mm);
                break;
            case 'Z':
                Z_MoveMM(mm);
                break;
            default:
                UART_Send("\r\nError: unknown axis\r\n");
                return;
            }

            /* Continue parsing after the number */
            q = endptr;
        }

        return;
    }

    /* ===== UNKNOWN ===== */
    UART_Send("\r\nUnknown command\r\n");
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
