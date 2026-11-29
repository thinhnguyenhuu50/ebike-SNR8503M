#include <stdio.h>
#include <stdarg.h>
#include "main.h"
#include "app_types.h"
#include "log.h"
GPIO_TypeDef fakeGPIOC, fakeGPIOG, fakeGPIOD; TIM_TypeDef fakeTIM5; EXTI_TypeDef fakeEXTI; uint32_t fake_tick;
static uint8_t g_max = 15;
bool settings_set_max_speed(uint8_t k, cmd_origin_t o) { (void)o; if (k < 10 || k > 35) return false; g_max = k; return true; }
uint8_t settings_get_max_speed(void) { return g_max; }
bool control_request_source(thr_src_t s, cmd_origin_t o, const char **why) { (void)o; if (s == THR_SRC_REMOTE) { if (why) *why = "remote throttle disabled"; return false; } return true; }
bool control_set_remote_throttle(uint16_t p) { (void)p; return false; }
uint32_t throttle_out_freq_hz(void) { return 5000; }
int board_reset_cause(void) { return 1; }
void log_write(log_level_t level, const char *tag, const char *fmt, ...) {
  va_list ap; va_start(ap, fmt); printf("    [log %d %s] ", level, tag); vprintf(fmt, ap); printf("\n"); va_end(ap); }
char log_level_char(uint8_t l) { return "DIWE"[l & 3]; }
