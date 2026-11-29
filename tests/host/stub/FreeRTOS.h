#pragma once
typedef void *TaskHandle_t;
#define taskSCHEDULER_RUNNING 2
#define taskSCHEDULER_NOT_STARTED 1
static inline int xTaskGetSchedulerState(void) { return taskSCHEDULER_NOT_STARTED; }
#define taskENTER_CRITICAL()
#define taskEXIT_CRITICAL()
static inline void xTaskNotifyGive(TaskHandle_t t) { (void)t; }
