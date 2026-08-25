#include "myDht11.h"
#include <string.h>
#include <stdio.h>
#include "tim.h"

static float s_latest_temperature = 0.0f;
static float s_latest_humidity = 0.0f;

/* 상태 머신 정의 */
typedef enum {
  DHT_STATE_IDLE = 0,
  DHT_STATE_WAIT_RESPONSE, // 응답 펄스(LOW 80us + HIGH 80us) 탐지 대기
  DHT_STATE_READ_DATA,     // 순수 40비트 데이터 수신
  DHT_STATE_DONE           // 완료
} dhtState_t;

static volatile dhtState_t s_dht_state = DHT_STATE_IDLE;
static volatile uint16_t   s_diff_buffer[40] = {0}; // 40비트 전용 버퍼
static volatile uint8_t    s_bit_index = 0;
static volatile uint32_t   s_last_captured = 0;

static void delayUs(uint32_t us)
{
  uint32_t start = DWT->CYCCNT;
  uint32_t ticks = us * (SystemCoreClock / 1000000);
  while ((DWT->CYCCNT - start) < ticks);
}

static void dht11SetPinOutput(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = DHT11_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

static void dht11SetPinCapture(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = DHT11_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP; // Input Capture 활성화를 위해 Push-Pull 사용
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;
  HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

void dht11Init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_TIM2_CLK_ENABLE();

  dht11SetPinOutput();
  HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
}

void dht11CaptureCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance != TIM2 || htim->Channel != HAL_TIM_ACTIVE_CHANNEL_1)
  {
    return;
  }

  uint32_t current_val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
  uint32_t diff = current_val - s_last_captured;
  s_last_captured = current_val;

  switch (s_dht_state)
  {
    case DHT_STATE_WAIT_RESPONSE:
      /* 센서 응답 펄스(약 120~220us) 감지 시 데이터 수신 상태로 전환 */
      if (diff >= 120 && diff <= 220)
      {
        s_bit_index = 0;
        s_dht_state = DHT_STATE_READ_DATA;
      }
      break;

    case DHT_STATE_READ_DATA:
      if (s_bit_index < 40)
      {
        s_diff_buffer[s_bit_index++] = (uint16_t)diff;
        if (s_bit_index >= 40)
        {
          HAL_TIM_IC_Stop_IT(&htim2, TIM_CHANNEL_1);
          s_dht_state = DHT_STATE_DONE;
        }
      }
      break;

    default:
      break;
  }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2)
  {
    dht11CaptureCallback(htim);
  }
}

bool dht11Read(dht11Data_t *data)
{
  uint8_t raw_bytes[5] = {0};

  memset((void *)s_diff_buffer, 0, sizeof(s_diff_buffer));
  s_bit_index = 0;
  s_dht_state = DHT_STATE_WAIT_RESPONSE;

  /* MCU Trigger 시작 신호 */
  dht11SetPinOutput();
  HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
  HAL_Delay(18);

  HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
  delayUs(20);
  dht11SetPinCapture();

  __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_CC1 | TIM_FLAG_UPDATE);
  __HAL_TIM_SET_COUNTER(&htim2, 0);
  s_last_captured = 0;
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);

  uint32_t timeout_tick = HAL_GetTick();
  while (s_dht_state != DHT_STATE_DONE)
  {
    if (HAL_GetTick() - timeout_tick > 30)
    {
      HAL_TIM_IC_Stop_IT(&htim2, TIM_CHANNEL_1);
      dht11SetPinOutput();
      HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);

      printf("[DHT11 ERROR] Timeout! State:%d | Bits:%d/40\r\n", s_dht_state, s_bit_index);
      return false;
    }
  }

  dht11SetPinOutput();
  HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);

  /* 40비트 변환 */
  for (uint8_t i = 0; i < 40; i++)
  {
    if (s_diff_buffer[i] > 95)
    {
      raw_bytes[i / 8] |= (1 << (7 - (i % 8)));
    }
  }

  uint8_t checksum = raw_bytes[0] + raw_bytes[1] + raw_bytes[2] + raw_bytes[3];
  if (checksum != raw_bytes[4] || (raw_bytes[0] == 0 && raw_bytes[2] == 0))
  {
    printf("[DHT11] Checksum fail! Raw: %02X %02X %02X %02X %02X\r\n",
           raw_bytes[0], raw_bytes[1], raw_bytes[2], raw_bytes[3], raw_bytes[4]);
    return false;
  }

  s_latest_humidity = (float)raw_bytes[0] + ((float)raw_bytes[1] * 0.1f);
  s_latest_temperature = (float)raw_bytes[2] + ((float)raw_bytes[3] * 0.1f);

  if (data)
  {
    data->humidity = s_latest_humidity;
    data->temperature = s_latest_temperature;
    data->is_valid = true;
  }

  return true;
}

float dht11GetTemperature(void)
{
  return s_latest_temperature;
}

float dht11GetHumidity(void)
{
  return s_latest_humidity;
}