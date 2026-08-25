#include "apMain.h"
#include "myAdc.h"
#include "myLcd1602.h"
#include "myUart.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_adc.h"
#include "myDht11.h"
#include "myi2c.h"
#include "myMpu6050.h"
#include "mySsd1306.h"
#include "myDs1302.h"
#include "myHcSr04.h"
#include "myGpio.h"
#include "rtc.h"
#include "tim.h"
#include "myTimer.h"


#include <stdint.h>
#include <stdio.h>
#include <string.h>

static mpu6050Data_t mpu_data = {0};
extern ADC_HandleTypeDef hadc1;
//extern TIM_HandleTypeDef htim2;

void apInit(void) { 
  uartInit();
  //adcInit();
  dht11Init();
  lcd1602Init();
  i2cScan();
  mpu6050Init();
  ssd1306Init();
  ds1302Init();
  hcSr04Init();
  timerInit();
}

float internal_temp=0;
//float water_depth = 0;
dht11Data_t dht_data = {0};
bool dht_status=false;
//char gx_str[];
// char gy_str[] = {};
// char gz_str[];
static ds1302Time_t rtc_time = {0};
float distance_cm = 0.0f;

void apMain(void) {

  // lcd1602Clear();
  // // lcd1602Cursor(0, 0);
  // // lcd1602Print("Hello LCD");
  // lcd1602Cursor(1, 0);
  // lcd1602Print("World!!");

  uint32_t tick_1000 = 0;
  uint32_t tick_250 = 0;
  uint32_t tick_100 = 0;
  uint32_t tick_50 = 0;

  ssd1306Clear();
  ssd1306DrawRect(0, 0, SSD1306_WIDTH, SSD1306_HEIGHT, SSD1306_COLOR_WHITE);
  ssd1306DrawString(8, 3, "STM32 MULTI-SENSOR", SSD1306_COLOR_WHITE);
  ssd1306DrawLine(4, 13, 124, 13, SSD1306_COLOR_WHITE);
  ssd1306Update();
  HAL_TIM_Base_Start_IT(&htim2);
  RTC_TimeTypeDef sTime;
  RTC_DateTypeDef sDate;

  HAL_TIM_Base_Start_IT(&htim3);
  HAL_TIM_Base_Start_IT(&htim4);

  while (1) {
    uint32_t current_tick = HAL_GetTick();
    timerLedUpdate();

    if(current_tick - tick_1000 >= 1000){
      tick_1000 = current_tick;

      ds1302GetDateTime(&rtc_time);
      printf(">sec:%02d\n", rtc_time.sec);
      hcSr04Read(&distance_cm);

      HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
      HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

      /* 시리얼 터미널로 실시간 날짜와 시간 출력 */
      printf("Date: 20%02d-%02d-%02d ", sDate.Year, sDate.Month, sDate.Date);
      printf("Time: %02d:%02d:%02d\r\n", sTime.Hours, sTime.Minutes, sTime.Seconds);

      HAL_Delay(1000);
    }

    if(current_tick - tick_250 >= 250){
      tick_250 = current_tick;

      adcUpdate();
      internal_temp=adcGetTemp();
      dht_status = dht11Read(&dht_data);
    
      lcd1602Clear();
      lcd1602Cursor(0, 0);
      lcd1602Printf("Temp %.1f | %.1f", internal_temp, dht_data.temperature);
      lcd1602Cursor(1, 0);
      lcd1602Printf("Humidity %.1f", dht_data.humidity);      
    }

    if(current_tick - tick_100 >= 100){
      tick_100 = current_tick;
      if(mpu6050Read(&mpu_data)){
        // printf(">acc_x:%.3f\r\n>acc_y:%.3f\r\n>acc_z:%.3f\r\n>gyro_x:%.3f\r\n>gyro_y:%.3f\r\n>gyro_z:%.3f\r\n",
        //   mpu_data.accel_x, mpu_data.accel_y, mpu_data.accel_z, mpu_data.gyro_x, mpu_data.gyro_y, mpu_data.gyro_z
        // );

        ssd1306Printf(8, 16, SSD1306_COLOR_WHITE, "GX: %.1f\n", mpu_data.gyro_x);
        ssd1306Printf(8, 29, SSD1306_COLOR_WHITE, "GY: %.1f\n", mpu_data.gyro_y);
        ssd1306Printf(8, 42, SSD1306_COLOR_WHITE, "GZ: %.1f\n", mpu_data.gyro_z);
        ssd1306Update();
      }
    }

    if(current_tick - tick_50 >= 50){
      tick_50 = current_tick;
    }

    //HAL_Delay(10);



    //printf(">temp:%.2f\n", internal_temp);
    //water_depth = adcGetWater();
    // printf(">water_mm:%.2f\n", water_depth);
    // printf(">water_raw:%lu\n", Adc_GetWaterRaw());
  }
}