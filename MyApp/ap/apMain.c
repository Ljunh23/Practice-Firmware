#include "apMain.h"
#include "myAdc.h"
#include "myLcd1602.h"
#include "myUart.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_adc.h"
#include "myDht11.h"
#include "myi2c.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>


extern ADC_HandleTypeDef hadc1;
void apInit(void) { 
  uartInit();
  adcInit();
  dht11Init();
  lcd1602Init();
  i2cScan();
}

float internal_temp=0;
//float water_depth = 0;
dht11Data_t dht_data = {0};
bool dht_status=false;

void apMain(void) {

  // lcd1602Clear();
  // // lcd1602Cursor(0, 0);
  // // lcd1602Print("Hello LCD");
  // lcd1602Cursor(1, 0);
  // lcd1602Print("World!!");


  while (1) {
    adcUpdate();
    internal_temp=adcGetTemp();
    dht_status = dht11Read(&dht_data);
    HAL_Delay(10);

    lcd1602Clear();
    lcd1602Cursor(0, 0);
    lcd1602Printf("Temp %.1f | %.1f", internal_temp, dht_data.temperature);
    lcd1602Cursor(1, 0);
    lcd1602Printf("Humidity %.1f", dht_data.humidity);

    //printf(">temp:%.2f\n", internal_temp);
    //water_depth = adcGetWater();
    // printf(">water_mm:%.2f\n", water_depth);
    // printf(">water_raw:%lu\n", Adc_GetWaterRaw());
  }
}