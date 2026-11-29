/**
 * @file    analog_in.c
 * @brief   ADC1 continuous scan with circular DMA; the CPU only averages.
 *
 * With 480-cycle sampling at ADCCLK = 21 MHz one 5-channel sequence takes
 * ~117 us, so the 16-sample buffer is refreshed every ~1.9 ms. The DMA
 * interrupts are disabled: nothing has to happen per conversion.
 */
#include "analog_in.h"

#include "adc.h"
#include "config.h"
#include "app_types.h"
#include "log.h"

#define AIN_SAMPLES      16U
#define APP_VREFINT_CAL_ADDR ((const uint16_t *)0x1FFF7A2AUL) /* @3.3 V, 30 degC */
#define APP_VREFINT_CAL_MV   3300U
#define RESTART_HOLDOFF_MS   20U /* treat inputs as invalid right after a restart */

extern DMA_HandleTypeDef hdma_adc1;

static uint16_t s_buf[AIN_COUNT * AIN_SAMPLES] __attribute__((aligned(4)));
static bool     s_config_ok;
static bool     s_running;
static uint32_t s_restart_ms;
static uint32_t s_restarts;

/* Expected channel per rank (ADC_CHANNEL_VREFINT == channel 17 on F4). */
static const uint32_t k_expected_channel[AIN_COUNT] = { 11U, 13U, 5U, 4U, 17U };

static bool sequence_matches(void)
{
    const uint32_t len = ((ADC1->SQR1 & ADC_SQR1_L) >> ADC_SQR1_L_Pos) + 1U;
    if (len != AIN_COUNT) {
        return false;
    }
    for (uint32_t rank = 0; rank < AIN_COUNT; rank++) {
        /* SQR3 holds ranks 1..6, 5 bits each. */
        uint32_t ch = (ADC1->SQR3 >> (5U * rank)) & 0x1FU;
        if (ch != k_expected_channel[rank]) {
            return false;
        }
    }
    return (hadc1.Init.ContinuousConvMode == ENABLE) &&
           (hadc1.Init.DMAContinuousRequests == ENABLE);
}

static bool start_dma(void)
{
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_buf, AIN_COUNT * AIN_SAMPLES) != HAL_OK) {
        return false;
    }
    /* Half/full transfer interrupts would fire ~1000x/s for nothing. */
    __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT | DMA_IT_TC);
    s_restart_ms = HAL_GetTick();
    return true;
}

bool analog_in_init(void)
{
    s_config_ok = sequence_matches();
    if (!s_config_ok) {
        LOG_E("ADC", "ADC1 sequence does not match docs/CUBEMX_CHECKLIST.md - inputs disabled");
        s_running = false;
        return false;
    }
    s_running = start_dma();
    if (!s_running) {
        LOG_E("ADC", "ADC DMA start failed");
    }
    return s_running;
}

static uint16_t map_permille(uint32_t v, uint32_t lo, uint32_t hi)
{
    if (v <= lo) {
        return 0U;
    }
    if (v >= hi) {
        return 1000U;
    }
    return (uint16_t)(((v - lo) * 1000U) / (hi - lo));
}

/**
 * Detects a stopped acquisition from hardware state (comparing the DMA
 * counter between reads could alias with the circular buffer period):
 * ADC overrun, DMA stream disabled (transfer error) or ADC switched off.
 * Returns true when the samples in the buffer are current.
 */
static bool check_running(void)
{
    const bool overrun = (ADC1->SR & ADC_SR_OVR) != 0U;
    const bool dma_on = (hdma_adc1.Instance->CR & DMA_SxCR_EN) != 0U;
    const bool adc_on = (ADC1->CR2 & ADC_CR2_ADON) != 0U;

    if (s_running && !overrun && dma_on && adc_on) {
        return (HAL_GetTick() - s_restart_ms) >= RESTART_HOLDOFF_MS;
    }
    s_restarts++;
    LOG_W("ADC", "ADC acquisition stopped (ovr=%u dma=%u adon=%u) - restart #%lu",
          (unsigned)overrun, (unsigned)dma_on, (unsigned)adc_on, (unsigned long)s_restarts);
    (void)HAL_ADC_Stop_DMA(&hadc1);
    ADC1->SR = ~ADC_SR_OVR; /* rc_w0: clear the overrun flag */
    s_running = start_dma();
    return false;
}

void analog_in_read(analog_t *out)
{
    uint32_t sum[AIN_COUNT] = { 0 };

    *out = (analog_t){ 0 };
    if (!s_config_ok) {
        return;
    }
    out->ok = check_running();

    /* Each halfword is written atomically by the DMA; mixing samples of two
     * consecutive sequences only smooths the average further. */
    for (uint32_t i = 0; i < AIN_SAMPLES; i++) {
        for (uint32_t ch = 0; ch < AIN_COUNT; ch++) {
            sum[ch] += s_buf[i * AIN_COUNT + ch];
        }
    }
    for (uint32_t ch = 0; ch < AIN_COUNT; ch++) {
        out->raw[ch] = (uint16_t)((sum[ch] + AIN_SAMPLES / 2U) / AIN_SAMPLES);
    }

    /* VDDA from the factory-calibrated internal reference. */
    uint32_t vdda = 3300U;
    if (out->raw[AIN_VREF] > 0U) {
        vdda = (APP_VREFINT_CAL_MV * (uint32_t)(*APP_VREFINT_CAL_ADDR)) / out->raw[AIN_VREF];
        vdda = APP_CLAMP(vdda, 2400U, 3600U);
    }
    out->vdda_mv = (uint16_t)vdda;
#define PIN_MV(raw) (((uint32_t)(raw) * vdda) / 4095U)

    /* Potentiometer: ratiometric to 3.3 V, use raw counts directly. */
    out->pot_permille = map_permille(out->raw[AIN_POT], CFG_POT_RAW_MIN, CFG_POT_RAW_MAX);

    /* External throttle: undo the divider to get the throttle wire voltage. */
    uint32_t ext_mv = (PIN_MV(out->raw[AIN_EXT]) *
                       (CFG_EXT_THR_DIV_R_TOP_OHM + CFG_EXT_THR_DIV_R_BOT_OHM)) /
                      CFG_EXT_THR_DIV_R_BOT_OHM;
    out->ext_mv = (uint16_t)APP_MIN(ext_mv, 65535U);
    out->ext_in_range = (ext_mv >= CFG_EXT_THR_FAULT_LOW_MV) &&
                        (ext_mv <= CFG_EXT_THR_FAULT_HIGH_MV);
    out->ext_permille = map_permille(ext_mv, CFG_EXT_THR_MIN_MV, CFG_EXT_THR_MAX_MV);

#if CFG_BATT_SENSE_ENABLE
    uint64_t batt = ((uint64_t)PIN_MV(out->raw[AIN_BATT]) *
                     (CFG_BATT_DIV_R_TOP_OHM + CFG_BATT_DIV_R_BOT_OHM)) /
                    CFG_BATT_DIV_R_BOT_OHM;
    out->batt_mv = (uint32_t)batt;
    out->batt_valid = out->batt_mv >= CFG_BATT_PRESENT_MIN_MV;
#endif

#if CFG_CURRENT_SENSE_ENABLE
    int64_t pin_uv = (int64_t)PIN_MV(out->raw[AIN_CURR]) * 1000;
    int64_t ma = ((pin_uv - (int64_t)CFG_CURR_ZERO_MV * 1000) * 1000) / (int64_t)CFG_CURR_UV_PER_A;
    out->curr_ma = (int32_t)ma;
    out->curr_valid = true;
#endif
#undef PIN_MV
}
