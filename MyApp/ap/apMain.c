#include "apMain.h"
#include "myAdc.h"
#include "myUart.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_adc.h"


#include <stdint.h>
#include <stdio.h>
#include <string.h>


extern ADC_HandleTypeDef hadc1;
void apInit(void) { 
  uartInit();
  adcInit();
  
}

float internal_temp=0;
float water_depth = 0;

void apMain(void) {

  while (1) {
    adcUpdate();
    internal_temp=adcGetTemp();
    water_depth = adcGetWater();
    printf(">temp:%.2f\n", internal_temp);
    printf(">water_mm:%.2f\n", water_depth);
    printf(">water_raw:%lu\n", Adc_GetWaterRaw());
    HAL_Delay(10);
  }
}