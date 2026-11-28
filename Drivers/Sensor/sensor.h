#ifndef INC_SENSOR_H_
#define INC_SENSOR_H_

#include "adc.h"
#include "cmsis_os.h" // For FreeRTOS API

// Extern the queues that will be created via CubeMX
extern osMessageQueueId_t potQueueHandle;

void StartTask_Sensor(void *argument);

#endif /* INC_SENSOR_H_ */