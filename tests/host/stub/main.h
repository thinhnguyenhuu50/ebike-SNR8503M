/* Host stubs for unit testing App/ modules */
#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct { volatile uint32_t IDR, MODER, BSRR; } GPIO_TypeDef;
typedef struct { volatile uint32_t CNT; } TIM_TypeDef;
typedef struct { volatile uint32_t IMR, PR; } EXTI_TypeDef;
extern GPIO_TypeDef fakeGPIOC, fakeGPIOG, fakeGPIOD;
extern TIM_TypeDef fakeTIM5; extern EXTI_TypeDef fakeEXTI;
#define TIM5 (&fakeTIM5)
#define EXTI (&fakeEXTI)
#define GPIO_PIN_2 0x0004u
#define GPIO_PIN_6 0x0040u
#define GPIO_PIN_7 0x0080u
#define GPIO_PIN_12 0x1000u
#define GPIO_PIN_13 0x2000u
#define GPIO_PIN_14 0x4000u
#define MOTOR_FG_Pin GPIO_PIN_7
#define MOTOR_FG_GPIO_Port (&fakeGPIOC)
#define HALL_A_Pin GPIO_PIN_12
#define HALL_B_Pin GPIO_PIN_13
#define HALL_C_Pin GPIO_PIN_14
#define HALL_A_GPIO_Port (&fakeGPIOG)
#define HALL_A_EXTI_IRQn 40
typedef struct { uint32_t Pin, Mode, Pull, Speed, Alternate; } GPIO_InitTypeDef;
#define GPIO_MODE_INPUT 0
#define GPIO_PULLDOWN 2
static inline void HAL_GPIO_Init(GPIO_TypeDef *p, GPIO_InitTypeDef *g) { (void)p; (void)g; }
static inline void HAL_NVIC_DisableIRQ(int irq) { (void)irq; }
extern uint32_t fake_tick;
static inline uint32_t HAL_GetTick(void) { return fake_tick; }
static inline uint32_t __get_PRIMASK(void) { return 0; }
static inline void __disable_irq(void) {}
static inline void __enable_irq(void) {}
static inline uint32_t __get_IPSR(void) { return 0; }
