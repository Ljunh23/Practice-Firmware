#include "myDht11.h"
#include "stm32f4xx_hal_gpio.h"

static float temperature = 0.0f;
static float humidity = 0.0f;

static void dht11SetPinOutput();
    
void dht11Init(void){

    dht11SetPinOutput();
    HAL_GPIO_WritePin(DH1T11, DHT11_PIN, GPIO_PIN_SET);
    
}
