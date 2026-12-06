/**
 * @file    test_main.c
 * @brief   Host unit tests: CRC, STM32 frame builders/parser, command
 *          execution, FG speed measurement, FG fault-code decoding, noise guard.
 *          Run: make -C tests/host
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "config.h"
#include "crc16.h"
#include "protocol.h"
#include "motor_sense.h"
#include "speed_cal.h"

static int fails;
static int crc_ok(const char *frame, size_t n) { /* frame incl. CR LF */
    const char *star = strrchr(frame, '*'); unsigned v;
    if (!star || frame[0] != '$' || sscanf(star + 1, "%4X", &v) != 1) return 0;
    return crc16_ccitt(frame + 1, (size_t)(star - frame - 1)) == v && star + 7 == frame + n; }
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

/* ---------- FG simulation helpers ---------- */
static uint32_t t_us;
static void fg_level(int high, uint32_t after_us) {
    t_us += after_us; fakeTIM5.CNT = t_us;
    if (high) fakeGPIOC.IDR |= MOTOR_FG_Pin; else fakeGPIOC.IDR &= ~MOTOR_FG_Pin;
    motor_sense_fg_isr();
}
static void update(motor_t *m) { fakeTIM5.CNT = t_us; fake_tick = t_us / 1000; motor_sense_update(m, fake_tick); }

int main(void) {
    /* CRC check value of CRC-16/CCITT-FALSE */
    CHECK(crc16_ccitt("123456789", 9) == 0x29B1);

    /* Speed limit calibration: the cap must reproduce the measured table */
    CHECK(speed_cal_table_valid());
    CHECK(speed_cal_duty_for_speed(55) == 445);
    CHECK(speed_cal_duty_for_speed(176) == 790);
    CHECK(speed_cal_duty_for_speed(256) == 1000);
    CHECK(speed_cal_duty_for_speed(300) == 1000);            /* clamped */
    CHECK(speed_cal_duty_for_speed(0) >= CFG_PWM_DUTY_MIN_PERMILLE);
    { uint16_t d10 = speed_cal_duty_for_speed(100);           /* ~57.8 % */
      CHECK(d10 > 570 && d10 < 585); }
    CHECK(speed_cal_output_cap(26) == 1000);
    CHECK(speed_cal_output_cap(30) == 1000);
    for (uint8_t k = CFG_MAX_SPEED_MIN_KMH; k < CFG_MAX_SPEED_MAX_KMH; k++)
        CHECK(speed_cal_output_cap(k) < speed_cal_output_cap(k + 1));
    { /* cap -> duty as control.c maps it (output_to_duty) */
      uint32_t c = speed_cal_output_cap(15);
      uint32_t d = CFG_PWM_DUTY_MIN_PERMILLE + c * (CFG_PWM_DUTY_MAX_PERMILLE - CFG_PWM_DUTY_MIN_PERMILLE) / 1000U;
      printf("limit 15 km/h -> cap %lu, duty %lu\n", (unsigned long)c, (unsigned long)d);
      CHECK(d >= 710 && d <= 725); }
    CHECK(speed_cal_full_duty_dkmh() == 256);

    /* TEL round trip */
    telemetry_t t = {0};
    t.uptime_ms = 12345; t.state = 3; t.src = 1; t.armed = 1; t.demand_permille = 456; t.out_permille = 400;
    t.duty_permille = 460; t.cap_permille = 714; t.gov_permille = 1000; t.max_speed_kmh = 25; t.speed_valid = 1;
    t.speed_dkmh = 183; t.motor_rpm = 192; t.batt_valid = 1; t.batt_mv = 38400; t.faults = 0; t.ext_mv = 2100;
    char buf[300];
    size_t n = proto_build_tel(buf, sizeof buf, 7, &t);
    printf("TEL (%zu): %s", n, buf);
    CHECK(n > 0 && n <= PROTO_LINE_MAX);
    CHECK(buf[n-2] == '\r' && buf[n-1] == '\n');
    proto_frame_t f;
    CHECK(crc_ok(buf, n));

    /* INF */
    n = proto_build_inf(buf, sizeof buf, 8); printf("INF (%zu): %s", n, buf); CHECK(n > 0);

    /* LOG with commas and '*' inside the message */
    log_entry_t e = { .seq = 1, .ms = 999, .level = 2 }; strcpy(e.tag, "SAFE"); strcpy(e.msg, "a,b*c, brake 1*2");
    n = proto_build_log(buf, sizeof buf, 9, &e); printf("LOG (%zu): %s", n, buf); CHECK(n > 0);
    CHECK(crc_ok(buf, n));

    /* ACK */
    n = proto_build_ack(buf, sizeof buf, 10, 42, ACK_OK, "maxs=25"); printf("ACK (%zu): %s", n, buf); CHECK(n > 0);

    /* CMD parsing + execution */
    char cmd[64]; char text[48];
    snprintf(cmd, sizeof cmd, "$CMD,5,MAXSPD,25"); 
    uint16_t c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    printf("CMD: %s\n", cmd);
    CHECK(proto_parse(cmd, &f)); CHECK(f.argc == 2);
    CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_OK); printf("  -> %s\n", text);
    snprintf(cmd, sizeof cmd, "$CMD,6,MAXSPD,36"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_ERR_RANGE); printf("  -> %s\n", text);
    snprintf(cmd, sizeof cmd, "$CMD,7,MAXSPD,2x"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_ERR_FORMAT);
    snprintf(cmd, sizeof cmd, "$CMD,8,SRC,2"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_ERR_DENIED);
    snprintf(cmd, sizeof cmd, "$CMD,9,THR,500"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_ERR_DENIED);
    snprintf(cmd, sizeof cmd, "$CMD,10,FOO"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_ERR_UNKNOWN);
    /* CON: console line; without console.c linked the weak hook denies it */
    snprintf(cmd, sizeof cmd, "$CMD,11,CON,status"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(f.argc == 2 && strcmp(f.argv[1], "status") == 0);
    CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == ACK_ERR_DENIED);
    snprintf(cmd, sizeof cmd, "$CMD,12,CON"); c = crc16_ccitt(cmd + 1, strlen(cmd) - 1); snprintf(cmd + strlen(cmd), 16, "*%04X", c);
    CHECK(proto_parse(cmd, &f)); CHECK(proto_exec_cmd(&f, ORIGIN_ESP, text, sizeof text) == (CFG_ALLOW_WEB_CONSOLE ? ACK_ERR_FORMAT : ACK_ERR_DENIED));
    /* corrupted frames */
    strcpy(cmd, "$CMD,5,MAXSPD,25*0000"); CHECK(!proto_parse(cmd, &f));
    strcpy(cmd, "$CMD,5,MAXSPD,25"); CHECK(!proto_parse(cmd, &f));
    strcpy(cmd, "CMD,5,MAXSPD,25*1234"); CHECK(!proto_parse(cmd, &f));
    strcpy(cmd, "$CMD,5,MAXSPD,25*12G4"); CHECK(!proto_parse(cmd, &f));

    /* ---------- FG: normal rotation at 25 km/h (geometry from config.h) ---------- */
    /* FG period [us] = 360000 * circ_mm / (km/h * pole_pairs * gear_x100) */
    const uint32_t fg_half_us = (uint32_t)((360000ULL * CFG_WHEEL_CIRCUMFERENCE_MM) /
                                           (25ULL * CFG_MOTOR_POLE_PAIRS * CFG_MOTOR_GEAR_RATIO_X100) / 2U);
    motor_t m;
    motor_sense_init();
    t_us = 1000000;
    for (int i = 0; i < 200; i++) { fg_level(1, fg_half_us); fg_level(0, fg_half_us); update(&m); }  /* control loop every ~10 ms */
    printf("normal: speed %u.%u km/h rpm %u valid %d fault %u\n", m.speed_dkmh/10, m.speed_dkmh%10, m.motor_rpm, m.speed_valid, m.module_fault);
    CHECK(m.speed_valid && m.speed_dkmh >= 248 && m.speed_dkmh <= 252 && m.module_fault == 0);
    /* stop: no more edges -> speed decays then 0 after timeout */
    t_us += 2000000; update(&m); CHECK(m.speed_dkmh == 0);

    /* ---------- FG: fault code 4 (locked rotor): 4 x (200 ms low, 200 ms high) then 2 s high ---------- */
    fg_level(1, 1000);   /* idle high */
    for (int g = 0; g < 3; g++) {
        for (int p = 0; p < 4; p++) { fg_level(0, (p == 0) ? 2000000 : 200000); fg_level(1, 200000); }
        update(&m);
    }
    fg_level(0, 2000000); /* start of next group ends the 3rd group */
    update(&m);
    printf("fault: code %u (%s) speed_valid %d\n", m.module_fault, app_module_fault_name(m.module_fault), m.speed_valid);
    CHECK(m.module_fault == 4 && !m.speed_valid);
    /* module recovers: FG stays low (standby) for > clear time */
    fg_level(1, 200000); fg_level(0, 200000);
    t_us += 10000000; update(&m);
    printf("after recovery: code %u\n", m.module_fault);
    CHECK(m.module_fault == 0);

    /* ---------- FG: slow rotation with ~200 ms low phases must NOT decode a fault ---------- */
    for (int i = 0; i < 40; i++) { fg_level(1, 200000); update(&m); fg_level(0, 200000); update(&m); } CHECK(m.module_fault == 0);
    printf("slow rotation: code %u speed %u.%u\n", m.module_fault, m.speed_dkmh/10, m.speed_dkmh%10);

    /* ---------- noise guard ---------- */
    fakeEXTI.IMR = 0xFFFFFFFF;
    for (int i = 0; i < 300; i++) { fg_level(i & 1, 10); }
    update(&m);
    CHECK(m.noise && (fakeEXTI.IMR & MOTOR_FG_Pin) == 0);
    t_us += 200000; update(&m); update(&m);
    CHECK((fakeEXTI.IMR & MOTOR_FG_Pin) != 0);
    printf("noise guard: masked then re-enabled OK\n");

    printf(fails ? "\n%d FAILURES\n" : "\nALL TESTS PASSED\n", fails);
    return fails != 0;
}
