#include "sensor.h"
#include "rs232.h" // For debug_log
#include "queue.h" // For xQueueOverwrite

// DMA destination buffer: written by the DMA controller, so it must be real
// storage (not a pointer) and volatile so the compiler re-reads it each time.
static volatile uint16_t adc_receive;

extern DMA_HandleTypeDef hdma_adc1;

static uint16_t sensor_GetPotentiometer(void){
	return adc_receive;
}

// ADC1 runs in continuous mode with circular DMA, so after this one call the
// DMA keeps adc_receive updated with the latest sample, with no CPU involvement.
static void sensor_Init(void){
	if (HAL_ADC_Start_DMA(&hadc1, (uint32_t*)&adc_receive, 1) != HAL_OK) {
		debug_log("ADC DMA start failed\r\n");
		return;
	}

	// HAL_ADC_Start_DMA enables the DMA half/full transfer interrupts. With a
	// 1-sample buffer they would fire on every conversion (~1.5 MHz) and starve
	// the CPU. Nothing needs them, so turn them off (error interrupt stays on).
	__HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT | DMA_IT_TC);
}

void StartTask_Sensor(void *argument)
{
    // Variables to hold the data
    uint16_t pot;

    sensor_Init();

    for(;;)
    {
        // Latest sample, continuously written by DMA
        pot = sensor_GetPotentiometer();

        debug_log("Pot: %u\r\n", pot);

        // Overwrite queues with latest values (queue depth must be 1, set in CubeMX)
        // Consumers use xQueuePeek to read without consuming.
        if(potQueueHandle != NULL) xQueueOverwrite((QueueHandle_t)potQueueHandle, &pot);

        osDelay(1000);
    }
}
