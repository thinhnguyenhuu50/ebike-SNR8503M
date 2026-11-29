/**
 * @file    console.h
 * @brief   RS232 debug console on USART1 (115200 8N1, DB9 via MAX232).
 *
 * Accepts human commands (type "help") and protocol "$CMD" frames.
 * Responses are emitted as log lines (tag "CON").
 * The task itself is the CubeMX-defined "CommandParser" task.
 */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

/** Starts USART1 reception (call before the scheduler starts). */
void console_init(void);

/** UART callbacks (dispatched from the HAL callbacks, ISR context). */
void console_on_rx_event(uint16_t pos);
void console_on_error(void);

/** CubeMX task entry ("CommandParser", code generation "As external"). */
void StartTask_CommandParser(void *argument);

#endif /* CONSOLE_H */
