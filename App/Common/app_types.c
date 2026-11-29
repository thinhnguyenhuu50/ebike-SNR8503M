/**
 * @file    app_types.c
 * @brief   Name tables for the shared enums.
 */
#include "app_types.h"

#include <stdio.h>
#include <string.h>

const char *app_src_name(thr_src_t src)
{
    switch (src) {
    case THR_SRC_POT:    return "POT";
    case THR_SRC_EXT:    return "EXT";
    case THR_SRC_REMOTE: return "REMOTE";
    default:             return "?";
    }
}

const char *app_state_name(ctrl_state_t st)
{
    switch (st) {
    case CTRL_ST_INIT:      return "INIT";
    case CTRL_ST_WAIT_ZERO: return "ARMING";
    case CTRL_ST_READY:     return "READY";
    case CTRL_ST_DRIVE:     return "DRIVE";
    case CTRL_ST_BRAKE:     return "BRAKE";
    case CTRL_ST_FAULT:     return "FAULT";
    default:                return "?";
    }
}

const char *app_origin_name(cmd_origin_t origin)
{
    switch (origin) {
    case ORIGIN_LCD:   return "LCD";
    case ORIGIN_ESP:   return "WEB";
    case ORIGIN_RS232: return "RS232";
    case ORIGIN_BOOT:  return "BOOT";
    default:           return "?";
    }
}

const char *app_module_fault_name(uint8_t code)
{
    /* SNR8503M user manual V1.0, section 6.1 "Onboard LED indication, FG
     * feedback signal": number of 200 ms low pulses on FG per fault type. */
    switch (code) {
    case 0:  return "none";
    case 1:  return "short circuit";
    case 2:  return "undervoltage";
    case 3:  return "overvoltage";
    case 4:  return "locked rotor";
    case 5:  return "system bias";
    case 6:  return "MOS overtemp";
    case 7:  return "MOS low temp";       /* "reserve" in the manual */
    case 8:  return "batt overtemp";      /* "reserve" in the manual */
    case 9:  return "batt low temp";      /* "reserve" in the manual */
    case 10: return "overcurrent";
    case 11: return "phase failure";      /* "reserve" in the manual */
    case 12: return "MOS self-test";
    default: return "unknown";
    }
}

void app_fault_string(uint32_t faults, uint8_t module_code, char *buf, uint32_t cap)
{
    static const struct { uint32_t bit; const char *name; } names[] = {
        { FLT_BATT_UV,      "UV"    },
        { FLT_BATT_OV,      "OV"    },
        { FLT_OVERCURRENT,  "OC"    },
        { FLT_THROTTLE,     "THR"   },
        { FLT_MODULE,       "MOD"   },
        { FLT_HALL,         "HALL"  },
        { FLT_ADC,          "ADC"   },
        { FLT_REMOTE_LINK,  "LINK"  },
        { FLT_SENSOR_NOISE, "NOISE" },
        { FLT_WDT_RESET,    "WDT"   },
        { FLT_EEPROM,       "EEP"   },
    };
    uint32_t used = 0;

    if (cap == 0U) {
        return;
    }
    buf[0] = '\0';
    for (uint32_t i = 0; i < APP_ARRAY_LEN(names); i++) {
        if ((faults & names[i].bit) == 0U) {
            continue;
        }
        int n;
        if (names[i].bit == FLT_MODULE && module_code != 0U) {
            n = snprintf(&buf[used], cap - used, "%sMOD%u(%s)", used ? " " : "",
                         (unsigned)module_code, app_module_fault_name(module_code));
        } else {
            n = snprintf(&buf[used], cap - used, "%s%s", used ? " " : "", names[i].name);
        }
        if (n < 0 || (uint32_t)n >= cap - used) {
            buf[cap - 1U] = '\0';
            return;
        }
        used += (uint32_t)n;
    }
    if (used == 0U) {
        (void)snprintf(buf, cap, "none");
    }
}
