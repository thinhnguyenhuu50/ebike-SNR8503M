/**
 * @file    settings.c
 * @brief   A/B redundant settings records in the AT24C512 (I2C1, 0xA0).
 */
#include "settings.h"

#include <stddef.h>
#include <string.h>

#include "cmsis_os.h"
#include "i2c.h"
#include "config.h"
#include "board.h"
#include "crc16.h"
#include "log.h"

#define SETTINGS_MAGIC    0x45424B31UL /* "EBK1" */
#define SETTINGS_VERSION  1U
#define EE_TIMEOUT_MS     20U
#define EE_WRITE_CYCLE_MS 10U          /* t_WR max 5 ms; poll up to 10 ms */

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t version;
    uint16_t seq;          /* incremented on every save                */
    uint8_t  max_speed_kmh;
    uint8_t  source;
    uint8_t  reserved[6];
    uint16_t crc;          /* CRC-16 over all preceding bytes          */
} settings_record_t;

_Static_assert(sizeof(settings_record_t) == 18U, "record layout");

static volatile uint8_t s_max_speed = CFG_MAX_SPEED_DEFAULT_KMH;
static volatile uint8_t s_source = CFG_DEFAULT_SOURCE;
static thr_src_t        s_boot_source = (thr_src_t)CFG_DEFAULT_SOURCE;
static uint16_t         s_seq;
static bool             s_next_slot_b;       /* slot to overwrite next   */
static volatile bool    s_dirty;
static volatile uint32_t s_dirty_since;
static bool             s_storage_ok = true;

/* Last values that are known to be in the EEPROM. */
static uint8_t s_saved_speed = 0xFFU;
static uint8_t s_saved_source = 0xFFU;

static bool ee_read(uint16_t addr, void *buf, uint16_t len)
{
    board_i2c_lock();
    HAL_StatusTypeDef st = HAL_I2C_Mem_Read(&hi2c1, CFG_EEPROM_I2C_ADDR, addr,
                                            I2C_MEMADD_SIZE_16BIT, (uint8_t *)buf, len,
                                            EE_TIMEOUT_MS);
    board_i2c_unlock();
    return st == HAL_OK;
}

static bool ee_write(uint16_t addr, const void *buf, uint16_t len)
{
    board_i2c_lock();
    HAL_StatusTypeDef st = HAL_I2C_Mem_Write(&hi2c1, CFG_EEPROM_I2C_ADDR, addr,
                                             I2C_MEMADD_SIZE_16BIT, (uint8_t *)buf, len,
                                             EE_TIMEOUT_MS);
    if (st == HAL_OK) {
        /* Acknowledge polling: the device NACKs while the write cycle runs. */
        st = HAL_TIMEOUT;
        for (uint32_t i = 0; i < EE_WRITE_CYCLE_MS; i++) {
            if (HAL_I2C_IsDeviceReady(&hi2c1, CFG_EEPROM_I2C_ADDR, 1, 2) == HAL_OK) {
                st = HAL_OK;
                break;
            }
            HAL_Delay(1);
        }
    }
    board_i2c_unlock();
    return st == HAL_OK;
}

static bool record_valid(const settings_record_t *r)
{
    return r->magic == SETTINGS_MAGIC && r->version == SETTINGS_VERSION &&
           r->crc == crc16_ccitt(r, offsetof(settings_record_t, crc)) &&
           r->max_speed_kmh >= CFG_MAX_SPEED_MIN_KMH && r->max_speed_kmh <= CFG_MAX_SPEED_MAX_KMH &&
           r->source < THR_SRC_REMOTE;
}

/* Sequence comparison that survives the 16-bit wrap. */
static bool seq_newer(uint16_t a, uint16_t b)
{
    return (int16_t)(a - b) > 0;
}

void settings_init(void)
{
    settings_record_t a, b;
    bool ok_a = ee_read(CFG_EEPROM_SETTINGS_ADDR_A, &a, sizeof(a));
    bool ok_b = ee_read(CFG_EEPROM_SETTINGS_ADDR_B, &b, sizeof(b));

    if (!ok_a && !ok_b) {
        s_storage_ok = false;
        LOG_E("SET", "EEPROM not responding - using defaults (max %u km/h)",
              (unsigned)CFG_MAX_SPEED_DEFAULT_KMH);
        return;
    }
    bool va = ok_a && record_valid(&a);
    bool vb = ok_b && record_valid(&b);
    const settings_record_t *use = NULL;

    if (va && vb) {
        use = seq_newer(b.seq, a.seq) ? &b : &a;
    } else if (va) {
        use = &a;
    } else if (vb) {
        use = &b;
    }

    if (use == NULL) {
        LOG_W("SET", "no valid settings in EEPROM - defaults (max %u km/h)",
              (unsigned)CFG_MAX_SPEED_DEFAULT_KMH);
        s_seq = 0U;
        s_next_slot_b = false;
        s_dirty = true; /* write the defaults once */
        s_dirty_since = HAL_GetTick();
        return;
    }

    s_max_speed = use->max_speed_kmh;
    s_saved_speed = use->max_speed_kmh;
    s_saved_source = use->source;
    s_seq = use->seq;
    s_next_slot_b = (use == &a); /* overwrite the older slot next time */
#if CFG_PERSIST_SOURCE
    s_boot_source = (thr_src_t)use->source;
    s_source = use->source;
#endif
    LOG_I("SET", "settings loaded from slot %c: max %u km/h (seq %u)", (use == &a) ? 'A' : 'B',
          (unsigned)s_max_speed, (unsigned)s_seq);
}

uint8_t settings_get_max_speed(void)
{
    return s_max_speed;
}

bool settings_set_max_speed(uint8_t kmh, cmd_origin_t origin)
{
    if (kmh < CFG_MAX_SPEED_MIN_KMH || kmh > CFG_MAX_SPEED_MAX_KMH) {
        LOG_W("SET", "rejected max speed %u km/h from %s (range %u..%u)", (unsigned)kmh,
              app_origin_name(origin), (unsigned)CFG_MAX_SPEED_MIN_KMH,
              (unsigned)CFG_MAX_SPEED_MAX_KMH);
        return false;
    }
    if (kmh != s_max_speed) {
        s_max_speed = kmh;
        s_dirty_since = HAL_GetTick();
        s_dirty = true;
        /* Slider drags produce one call per step: keep those at debug level,
         * the EEPROM save logs the final value. */
        log_write((origin == ORIGIN_LCD) ? LOG_LVL_DEBUG : LOG_LVL_INFO, "SET",
                  "max speed %u km/h (from %s)", (unsigned)kmh, app_origin_name(origin));
    }
    return true;
}

thr_src_t settings_get_boot_source(void)
{
    return s_boot_source;
}

void settings_note_source(thr_src_t src)
{
#if CFG_PERSIST_SOURCE
    if (src < THR_SRC_REMOTE && src != s_source) {
        s_source = (uint8_t)src;
        s_dirty_since = HAL_GetTick();
        s_dirty = true;
    }
#else
    (void)src;
#endif
}

void settings_service(uint32_t now_ms)
{
    if (!s_dirty || (now_ms - s_dirty_since) < CFG_SETTINGS_SAVE_DELAY_MS) {
        return;
    }
    /* Clear first: a change arriving while we write sets it again. */
    s_dirty = false;
    const uint8_t speed = s_max_speed;
    const uint8_t source = s_source;
    if (speed == s_saved_speed && source == s_saved_source) {
        return; /* changed and changed back: nothing to write */
    }

    settings_record_t r;
    memset(&r, 0, sizeof(r));
    r.magic = SETTINGS_MAGIC;
    r.version = SETTINGS_VERSION;
    r.seq = (uint16_t)(s_seq + 1U);
    r.max_speed_kmh = speed;
    r.source = source;
    r.crc = crc16_ccitt(&r, offsetof(settings_record_t, crc));

    const uint16_t addr = s_next_slot_b ? CFG_EEPROM_SETTINGS_ADDR_B : CFG_EEPROM_SETTINGS_ADDR_A;
    settings_record_t check;
    bool ok = ee_write(addr, &r, sizeof(r)) && ee_read(addr, &check, sizeof(check)) &&
              memcmp(&r, &check, sizeof(r)) == 0;
    if (ok) {
        s_seq = r.seq;
        s_next_slot_b = !s_next_slot_b;
        s_saved_speed = speed;
        s_saved_source = source;
        s_storage_ok = true;
        LOG_I("SET", "saved to EEPROM slot %c (max %u km/h)", (addr == CFG_EEPROM_SETTINGS_ADDR_A) ? 'A' : 'B',
              (unsigned)speed);
    } else {
        s_storage_ok = false;
        s_dirty = true; /* retry after another delay */
        s_dirty_since = now_ms;
        LOG_E("SET", "EEPROM write failed (slot 0x%04X)", (unsigned)addr);
    }
}

bool settings_save_pending(void)
{
    return s_dirty;
}

bool settings_storage_ok(void)
{
    return s_storage_ok;
}
