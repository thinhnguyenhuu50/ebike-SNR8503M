/**
 * @file    board_callbacks.c
 * @brief   The single definition of each (weak) HAL callback used by the
 *          application, dispatching to the owning module.
 */
#include "main.h"
#include "cmsis_os.h"
#include "usart.h"
#include "console.h"
#include "esp_link.h"
#include "motor_sense.h"
#include "safety.h"

/* CubeMX binary semaphore guarding the USART1 TX DMA (see log_tx.c). */
extern osSemaphoreId_t uart_tx_semHandle;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BRAKE_IN_Pin) {
        safety_brake_isr();
    } else if (GPIO_Pin == MOTOR_FG_Pin) {
        motor_sense_fg_isr();
    } else if ((GPIO_Pin & (HALL_A_Pin | HALL_B_Pin | HALL_C_Pin)) != 0U) {
        motor_sense_hall_isr();
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        (void)osSemaphoreRelease(uart_tx_semHandle);
    } else if (huart->Instance == USART2) {
        esp_link_on_tx_done();
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART1) {
        console_on_rx_event(Size);
    } else if (huart->Instance == USART2) {
        esp_link_on_rx_event();
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    /* Only act when the error stopped the reception (ORE / DMA error). */
    if (huart->RxState != HAL_UART_STATE_READY) {
        return;
    }
    if (huart->Instance == USART1) {
        console_on_error();
    } else if (huart->Instance == USART2) {
        esp_link_on_error();
    }
}
