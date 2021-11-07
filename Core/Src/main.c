/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "fatfs.h"
#include "rtc.h"
#include "sdmmc.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd.h"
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
volatile uint32_t ind_color = GREEN;
volatile uint8_t state[20];


volatile uint32_t cntr[CNTS];
volatile uint16_t save = 0;    //0 = do nothing or save if cnt_ix!= 0 or  = countdown before save
volatile uint16_t cnt_ix = 0;	//where save next value on pulse

HAL_SD_CardCIDTypedef pCID;
HAL_SD_CardCSDTypedef pCSD;
HAL_SD_CardInfoTypeDef pCardInfo;

extern FATFS SDFatFS;    /* File system object for SD logical drive */
extern FIL SDFile;       /* File object for SD */


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

	/* Configure the MPU attributes for the QSPI 256MB without instruction access */
  MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
  MPU_InitStruct.Number           = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress      = QSPI_BASE;
  MPU_InitStruct.Size             = MPU_REGION_SIZE_256MB;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
  MPU_InitStruct.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL1;
  MPU_InitStruct.SubRegionDisable = 0x00;
  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /* Configure the MPU attributes for the QSPI 8MB (QSPI Flash Size) to Cacheable WT */
  MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
  MPU_InitStruct.Number           = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress      = QSPI_BASE;
  MPU_InitStruct.Size             = MPU_REGION_SIZE_8MB;
  MPU_InitStruct.AccessPermission = MPU_REGION_PRIV_RO;
  MPU_InitStruct.IsBufferable     = MPU_ACCESS_BUFFERABLE;
  MPU_InitStruct.IsCacheable      = MPU_ACCESS_CACHEABLE;
  MPU_InitStruct.IsShareable      = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL1;
  MPU_InitStruct.SubRegionDisable = 0x00;
  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

static void CPU_CACHE_Enable(void)
{
  /* Enable I-Cache */
  SCB_EnableICache();

  /* Enable D-Cache */
  SCB_EnableDCache();
}

static void LED_Blink(uint32_t Hdelay,uint32_t Ldelay)
{
	HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin,GPIO_PIN_SET);
	HAL_Delay(Hdelay - 1);
	HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin,GPIO_PIN_RESET);
	HAL_Delay(Ldelay-1);
}

/**
  * @brief  Get the current time and date.
  * @param
  * @retval None
  */
static void RTC_CalendarShow(RTC_DateTypeDef *sdatestructureget,RTC_TimeTypeDef *stimestructureget)
{
  /* Both time and date must be obtained or RTC cannot be read next time */
  /* Get the RTC current Time */
  HAL_RTC_GetTime(&hrtc, stimestructureget, RTC_FORMAT_BIN);
  /* Get the RTC current Date */
  HAL_RTC_GetDate(&hrtc, sdatestructureget, RTC_FORMAT_BIN);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
	  FRESULT res;
	  uint32_t byteswritten, bytesread;
	  uint8_t wtext[] = "This is STM32 working with FatFs";
	  uint8_t rtext[100];

	MPU_Config();
	CPU_CACHE_Enable();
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
  MX_RTC_Init();
  MX_SPI4_Init();
  MX_TIM1_Init();
  MX_SDMMC1_SD_Init();
  MX_FATFS_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
	LCD_Test();


	/*while(1){
			HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin,GPIO_PIN_SET);
			HAL_Delay(10);
			HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin,GPIO_PIN_RESET);
			HAL_Delay(90);
	}*/

	uint8_t text[20];
	RTC_DateTypeDef sdatestructureget;
	RTC_TimeTypeDef stimestructureget;

	uint16_t len = 0;
	char str[120] =  {0,};

	ind_color = GREEN;
	sprintf((char *)&state,"READY");

	HAL_Delay(500);


	if (HAL_SD_Init(&hsd1) != HAL_OK){
		ind_color = RED;
		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
		sprintf((char *)&state,"HSD");
		LCD_ShowString(16+6, 0, 70, 16, 16, state);
		while (1) { asm("NOP"); }
	}

	if (HAL_SD_GetCardCID(&hsd1, &pCID) != HAL_OK){
		ind_color = RED;
		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
		sprintf((char *)&state,"GETCRD");
		LCD_ShowString(16+6, 0, 70, 16, 16, state);
		while (1) { asm("NOP"); }
	}
	if (HAL_SD_GetCardCSD(&hsd1, &pCSD) != HAL_OK){
		ind_color = RED;
		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
		sprintf((char *)&state,"CSD");
		LCD_ShowString(16+6, 0, 70, 16, 16, state);
		while (1) { asm("NOP"); }
	}
	if (HAL_SD_GetCardInfo(&hsd1, &pCardInfo) != HAL_OK){
		ind_color = RED;
		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
		sprintf((char *)&state,"CRDINF");
		LCD_ShowString(16+6, 0, 70, 16, 16, state);
		while (1) { asm("NOP"); }
	}


	HAL_Delay(50);




	  if(f_mount(&SDFatFS, (TCHAR const*)SDPath, 0) != FR_OK) {
			ind_color = RED;
			ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
			sprintf((char *)&state,"MOUNT");
			LCD_ShowString(16+6, 0, 70, 16, 16, state);
			while (1) { asm("NOP"); }
	  } else {
		  	res = f_open(&SDFile, "SAVE.TXT", FA_WRITE | FA_CREATE_NEW);
			if (res != FR_OK) {
				ind_color = RED;
				ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
				sprintf((char *)&state,"FOPEN");
				LCD_ShowString(16+6, 0, 70, 16, 16, state);
				while (1) { asm("NOP"); }
			} else {
				res = f_write(&SDFile, wtext, sizeof(wtext), (void *)&byteswritten);

				if((byteswritten == 0) || (res != FR_OK)){
					ind_color = RED;
					ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
					sprintf((char *)&state,"FWIRTE");
					LCD_ShowString(16+6, 0, 70, 16, 16, state);
					while (1) { asm("NOP"); }
				}
			}

	  }




	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);		//on first pulse we will start timer to count microseconds and start timer to ignore some pulses in LC contour during AFTER_FILTER  microseconds (or this setting will be overrided from sd memory)



  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	//RTC_CalendarShow(&sdatestructureget,&stimestructureget);

	//sprintf((char *)&text,"Uptime: %02d:%02d:%02d", stimestructureget.Hours, stimestructureget.Minutes, stimestructureget.Seconds);

	ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
	LCD_ShowString(16+6, 0, 70, 16, 16, state);



	//LED_Blink(3,500);


	if (cnt_ix && save == 0) {
		HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);			//disable pulse catching

		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, ST7735Ctx.Width, ST7735Ctx.Height, BLACK);
		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
		LCD_ShowString(16+6, 0, 70, 16, 16, state);

		sprintf((char *)&text,"Pulses: %i", cnt_ix);
		LCD_ShowString(0, 40, 200, 16, 16, text);


		sprintf((char *)&text,"Time: %04d ms", cntr[cnt_ix-1]/1000);
		LCD_ShowString(0, 58, 200, 16, 16, text);

		ind_color = BLUE;
		sprintf((char *)&state,"SAVES");

		ST7735_LCD_Driver.FillRect(&st7735_pObj, 0, 0, 16, 16, ind_color);
		LCD_ShowString(16+6, 0, 70, 16, 16, state);



		if (cnt_ix == CNTS-1) {
			ind_color = RED;
			LCD_ShowString(16+6, 0, 70, 16, 16, state);
			sprintf((char *)&state,"OVRFLW");

			if((res != FR_OK)) {
				while (1) { asm("NOP"); }
			}
		}




		/*
		if (f_open(&SDFile, "SAVE.TXT", FA_WRITE | FA_OPEN_ALWAYS) != FR_OK) {
			ind_color = RED;
			LCD_ShowString(16+6, 0, 70, 16, 16, state);
			sprintf((char *)&state,"SD_ERR");
			if((res != FR_OK)) {
				while (1) { asm("NOP"); }
			}
		} else {
				res = f_lseek(&SDFile, f_size(&SDFile));

				for (int i = 0; i < cnt_ix; i++) {
					len = sprintf(str, "%i %lu\r\n", i, cntr[i]);
					res = f_write(&SDFile, str, len, (void *)&byteswritten);

					if((byteswritten == 0) || (res != FR_OK)) {
						ind_color = RED;
						LCD_ShowString(16+6, 0, 70, 16, 16, state);
						sprintf((char *)&state,"WR_ERR");

					  	f_close(&SDFile);
					  	while (1) { asm("NOP"); }
					}
				}

				f_close(&SDFile);
		}
		*/

//						len = sprintf(str, "%i/%i %lu\r\n", i, cnt_ix, cntr[i]);
//					    CDC_Transmit_FS((uint8_t*)str, len);
					    //HAL_Delay(50);

		cnt_ix = 0;

		ind_color = GREEN;
		LCD_ShowString(16+6, 0, 70, 16, 16, state);
		sprintf((char *)&state,"READY");


			//RESET TOTAL TIME COUNTER
	    HAL_TIM_Base_Stop(&htim2);
	    __HAL_TIM_SET_COUNTER(&htim2, 0x0000);

	    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);			//Enable pulse catching

		}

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);
  /** Macro to configure the PLL clock source
  */
  __HAL_RCC_PLL_PLLSOURCE_CONFIG(RCC_PLLSOURCE_HSE);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 20;
  RCC_OscInitStruct.PLL.PLLR = 4;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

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

#ifdef  USE_FULL_ASSERT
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
