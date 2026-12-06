/**
 * @file    board.c
 * @brief   Board-level services (see board.h).
 */
#include "board.h"

#include <stdio.h>
#include <string.h>

#include "cmsis_os.h"
#include "iwdg.h"
#include "i2c.h"
#include "config.h"
#include "app_crit.h"
#include "throttle_out.h"

/* -------------------------------------------------------------------------- */
/* Crash record: lives in CCM RAM, which the startup code neither copies nor  */
/* zeroes (see STM32F407XX_FLASH.ld / startup_stm32f407xx.s), so it survives  */
/* a reset (but not a power cycle).                                           */
/* -------------------------------------------------------------------------- */
#define CRASH_MAGIC 0x43525348UL /* "CRSH" */

typedef struct {
    uint32_t magic;
    uint32_t type;
    uint32_t pc;
    uint32_t lr;
    uint32_t cfsr;
    uint32_t hfsr;
    char     task[16];
    uint32_t check;
} crash_record_t;

static crash_record_t s_crash __attribute__((section(".ccmram")));
static crash_record_t s_prev_crash;
static bool           s_have_prev_crash;
static reset_cause_t  s_reset_cause = RST_UNKNOWN;
static osMutexId_t    s_i2c_mutex;

static uint32_t crash_check(const crash_record_t *r)
{
    const uint32_t *w = (const uint32_t *)r;
    uint32_t sum = 0x5AA5A55AUL;
    for (size_t i = 0; i < offsetof(crash_record_t, check) / 4U; i++) {
        sum = (sum << 5) + (sum >> 27) + w[i];
    }
    return sum;
}

void board_preinit(void)
{
    uint32_t csr = RCC->CSR;

    if (csr & RCC_CSR_IWDGRSTF) {
        s_reset_cause = RST_IWDG;
    } else if (csr & RCC_CSR_WWDGRSTF) {
        s_reset_cause = RST_WWDG;
    } else if (csr & RCC_CSR_LPWRRSTF) {
        s_reset_cause = RST_LOW_POWER;
    } else if (csr & RCC_CSR_SFTRSTF) {
        s_reset_cause = RST_SOFTWARE;
    } else if (csr & RCC_CSR_PORRSTF) {
        s_reset_cause = RST_POWER_ON;
    } else if (csr & RCC_CSR_BORRSTF) {
        s_reset_cause = RST_BROWN_OUT;
    } else if (csr & RCC_CSR_PINRSTF) {
        s_reset_cause = RST_PIN;
    }
    RCC->CSR |= RCC_CSR_RMVF; /* clear the flags for the next reset */

    if (s_reset_cause != RST_POWER_ON && s_crash.magic == CRASH_MAGIC &&
        s_crash.check == crash_check(&s_crash)) {
        s_prev_crash = s_crash;
        s_prev_crash.task[sizeof(s_prev_crash.task) - 1U] = '\0';
        s_have_prev_crash = true;
    }
    memset(&s_crash, 0, sizeof(s_crash));

#if CFG_DEBUG_FREEZE_IWDG
    __HAL_DBGMCU_FREEZE_IWDG();
#endif
}

void board_rtos_init(void)
{
    static const osMutexAttr_t attr = { .name = "i2c1", .attr_bits = osMutexPrioInherit };
    s_i2c_mutex = osMutexNew(&attr);
}

reset_cause_t board_reset_cause(void)
{
    return s_reset_cause;
}

const char *board_reset_cause_name(reset_cause_t cause)
{
    switch (cause) {
    case RST_POWER_ON:  return "power-on";
    case RST_BROWN_OUT: return "brown-out";
    case RST_PIN:       return "reset pin";
    case RST_SOFTWARE:  return "software";
    case RST_IWDG:      return "IWDG watchdog";
    case RST_WWDG:      return "WWDG watchdog";
    case RST_LOW_POWER: return "low-power";
    default:            return "unknown";
    }
}

bool board_previous_crash(char *buf, size_t cap)
{
    static const char *const names[] = {
        "?", "NMI", "HardFault", "MemManage", "BusFault", "UsageFault",
        "stack overflow", "malloc failed", "Error_Handler", "supervisor",
    };
    if (!s_have_prev_crash || cap == 0U) {
        return false;
    }
    const char *name = (s_prev_crash.type < (sizeof(names) / sizeof(names[0])))
                       ? names[s_prev_crash.type] : "?";
    (void)snprintf(buf, cap, "%s task=%s pc=0x%08lX lr=0x%08lX cfsr=0x%08lX hfsr=0x%08lX",
                   name, s_prev_crash.task[0] ? s_prev_crash.task : "-",
                   (unsigned long)s_prev_crash.pc, (unsigned long)s_prev_crash.lr,
                   (unsigned long)s_prev_crash.cfsr, (unsigned long)s_prev_crash.hfsr);
    return true;
}

void board_cpu_fault(board_fault_t type, const char *task_name)
{
    /* 1. Throttle to zero first, at register level (no HAL, no RTOS). */
    throttle_out_hard_kill();

    /* 2. Record what happened. If the fault interrupted thread mode the
     *    exception frame is on the process stack: r0 r1 r2 r3 r12 lr pc xpsr. */
    s_crash.magic = CRASH_MAGIC;
    s_crash.type  = (uint32_t)type;
    s_crash.cfsr  = SCB->CFSR;
    s_crash.hfsr  = SCB->HFSR;
    s_crash.pc    = 0U;
    s_crash.lr    = 0U;
    if (type <= BOARD_FAULT_USAGE && (SCB->ICSR & SCB_ICSR_RETTOBASE_Msk) != 0U) {
        const uint32_t *frame = (const uint32_t *)__get_PSP();
        if ((uint32_t)frame >= 0x10000000UL) {
            s_crash.lr = frame[5];
            s_crash.pc = frame[6];
        }
    }
    memset(s_crash.task, 0, sizeof(s_crash.task));
    if (task_name == NULL && xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        TaskHandle_t cur = xTaskGetCurrentTaskHandle();
        task_name = (cur != NULL) ? pcTaskGetName(cur) : NULL;
    }
    if (task_name != NULL) {
        strncpy(s_crash.task, task_name, sizeof(s_crash.task) - 1U);
    }
    s_crash.check = crash_check(&s_crash);

    /* 3. With a debugger attached, stay in the caller's endless loop so the
     *    state can be inspected; otherwise reset right away. */
    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0U) {
        return;
    }
    NVIC_SystemReset();
}

void board_wdg_refresh(void)
{
    (void)HAL_IWDG_Refresh(&hiwdg);
}

void board_i2c_lock(void)
{
    if (s_i2c_mutex != NULL && !app_in_isr() &&
        xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        (void)osMutexAcquire(s_i2c_mutex, osWaitForever);
    }
}

/* Roughly 'us' microseconds of busy waiting (bit-banged bus recovery). */
static void i2c_delay_us(uint32_t us)
{
    volatile uint32_t n = (SystemCoreClock / 4000000U) * us;
    while (n-- > 0U) {
    }
}

void board_i2c_recover(void)
{
    /* I2C1 is on PB6 (SCL) / PB7 (SDA), see Core/Src/i2c.c. */
    const uint16_t scl = GPIO_PIN_6;
    const uint16_t sda = GPIO_PIN_7;

    (void)HAL_I2C_DeInit(&hi2c1);

    GPIO_InitTypeDef g = { 0 };
    g.Pin = scl | sda;
    g.Mode = GPIO_MODE_OUTPUT_OD;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(GPIOB, scl | sda, GPIO_PIN_SET);
    HAL_GPIO_Init(GPIOB, &g);
    i2c_delay_us(10U);

    /* A slave stuck in the middle of a byte holds SDA low: clock it out. */
    for (uint32_t i = 0; i < 9U && HAL_GPIO_ReadPin(GPIOB, sda) == GPIO_PIN_RESET; i++) {
        HAL_GPIO_WritePin(GPIOB, scl, GPIO_PIN_RESET);
        i2c_delay_us(5U);
        HAL_GPIO_WritePin(GPIOB, scl, GPIO_PIN_SET);
        i2c_delay_us(5U);
    }
    /* STOP condition: SDA low -> high while SCL is high. */
    HAL_GPIO_WritePin(GPIOB, sda, GPIO_PIN_RESET);
    i2c_delay_us(5U);
    HAL_GPIO_WritePin(GPIOB, scl, GPIO_PIN_SET);
    i2c_delay_us(5U);
    HAL_GPIO_WritePin(GPIOB, sda, GPIO_PIN_SET);
    i2c_delay_us(5U);

    /* Reset the peripheral (clears a stuck BUSY/MSL/START state), then let
     * HAL_I2C_Init -> HAL_I2C_MspInit restore the pins and the settings. */
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_I2C1_FORCE_RESET();
    __HAL_RCC_I2C1_RELEASE_RESET();
    hi2c1.State = HAL_I2C_STATE_RESET;
    (void)HAL_I2C_Init(&hi2c1);
}

void board_i2c_unlock(void)
{
    if (s_i2c_mutex != NULL && !app_in_isr() &&
        xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        (void)osMutexRelease(s_i2c_mutex);
    }
}

bool board_esp_ready(void)
{
    return HAL_GPIO_ReadPin(ESP_BUSY_GPIO_Port, ESP_BUSY_Pin) == GPIO_PIN_SET;
}

void board_esp_power(bool on)
{
    HAL_GPIO_WritePin(ESP_POWER_GPIO_Port, ESP_POWER_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* -------------------------------------------------------------------------- */
/* HAL_Delay override                                                         */
/* -------------------------------------------------------------------------- */
/**
 * The weak HAL implementation busy-waits on the tick. Inside tasks that burns
 * CPU and starves lower priority tasks (the LCD init alone waits ~1.1 s), so
 * once the scheduler runs we block the calling task instead.
 */
void HAL_Delay(uint32_t Delay)
{
    if (!app_in_isr() && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        vTaskDelay(pdMS_TO_TICKS(Delay) + 1U); /* +1: wait at least Delay ms */
        return;
    }
    uint32_t start = HAL_GetTick();
    uint32_t wait = Delay;
    if (wait < HAL_MAX_DELAY) {
        wait += 1U;
    }
    while ((HAL_GetTick() - start) < wait) {
    }
}
