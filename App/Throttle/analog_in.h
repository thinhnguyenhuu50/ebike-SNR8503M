/**
 * @file    analog_in.h
 * @brief   ADC1 scan (DMA, circular) of all analog inputs + conversions.
 *
 * Required CubeMX regular sequence (docs/CUBEMX_CHECKLIST.md):
 *   rank 1: IN11 PC1  onboard potentiometer VR1 (via LM358 buffer)
 *   rank 2: IN13 PC3  external Hall throttle (via 10k/15k divider)
 *   rank 3: IN5  PA5  battery voltage (via 100k/5.6k divider)
 *   rank 4: IN4  PA4  optional current sensor
 *   rank 5: VREFINT   internal reference (VDDA measurement)
 * The sequence is verified at runtime; a mismatch raises FLT_ADC.
 */
#ifndef ANALOG_IN_H
#define ANALOG_IN_H

#include <stdbool.h>
#include <stdint.h>

enum { AIN_POT = 0, AIN_EXT, AIN_BATT, AIN_CURR, AIN_VREF, AIN_COUNT };

typedef struct {
    bool     ok;               /**< ADC configured as expected and running  */
    uint16_t raw[AIN_COUNT];   /**< averaged 12-bit counts                  */
    uint16_t vdda_mv;          /**< measured analog supply                  */

    uint16_t pot_permille;     /**< potentiometer position 0..1000          */

    uint16_t ext_mv;           /**< voltage on the throttle wire            */
    uint16_t ext_permille;     /**< throttle position 0..1000               */
    bool     ext_in_range;     /**< within the plausible voltage window     */

    bool     batt_valid;       /**< divider connected and feature enabled   */
    uint32_t batt_mv;

    bool     curr_valid;       /**< feature enabled                         */
    int32_t  curr_ma;
} analog_t;

/** Verifies the ADC sequence and starts the circular DMA. */
bool analog_in_init(void);

/** Averages the DMA buffer and converts to engineering units.
 *  Also detects a stalled DMA and restarts the ADC. Task context. */
void analog_in_read(analog_t *out);

#endif /* ANALOG_IN_H */
