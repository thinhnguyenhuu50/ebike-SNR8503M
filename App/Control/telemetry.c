/**
 * @file    telemetry.c
 * @brief   Telemetry snapshot guarded by a short critical section (the
 *          struct is ~100 bytes, the copy takes well under 1 us).
 */
#include "telemetry.h"

#include "app_crit.h"

static telemetry_t s_tel;

void telemetry_publish(const telemetry_t *t)
{
    app_crit_t c = app_crit_enter();
    s_tel = *t;
    app_crit_exit(c);
}

void telemetry_get(telemetry_t *t)
{
    app_crit_t c = app_crit_enter();
    *t = s_tel;
    app_crit_exit(c);
}
