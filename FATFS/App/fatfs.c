/**
  ******************************************************************************
  * @file   fatfs.c
  * @brief  Code for fatfs applications
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
  *
  ******************************************************************************
  */

#include "fatfs.h"
#include "main.h"

uint8_t retSD;    /* Return value for SD */
char SDPath[4];   /* SD logical drive path */
FATFS SDFatFS;    /* File system object for SD logical drive */
FIL SDFile;       /* File object for SD */

/* USER CODE BEGIN Variables */
uint8_t workBuffer[_MAX_SS];
/* USER CODE END Variables */


void sd_err(uint8_t c) {
	uint32_t cycle;

	while(1){
		cycle = 1000;

		for (uint8_t i = 1; i < c; ++i) {
			HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin, GPIO_PIN_SET);
			HAL_Delay(20);
			HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin, GPIO_PIN_RESET);
			HAL_Delay(180);
			cycle = cycle - 200;
		}

		HAL_GPIO_WritePin(E3_GPIO_Port,E3_Pin, GPIO_PIN_RESET);
		HAL_Delay(cycle);
	}
}


void MX_FATFS_Init(void) {
  /*## FatFS: Link the SD driver ###########################*/
  retSD = FATFS_LinkDriver(&SD_Driver, SDPath);

  /* USER CODE BEGIN Init */
  /* additional user code for init */


  /* USER CODE END Init */
}

/**
  * @brief  Gets Time from RTC
  * @param  None
  * @retval Time in DWORD
  */
DWORD get_fattime(void)
{
  /* USER CODE BEGIN get_fattime */
  return 0;
  /* USER CODE END get_fattime */
}

/* USER CODE BEGIN Application */

/* USER CODE END Application */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
