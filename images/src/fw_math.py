"""Integer arithmetic of the System A firmware, reproduced for the report figures.

Sources: App/config.h (constants, CFG_SPEED_CAL_TABLE), App/Control/speed_cal.c
(speed_cal_duty_for_speed, speed_cal_output_cap), App/Control/control.c
(apply_deadband, output_to_duty, CFG_LIMIT_MODE_SCALE). C integer division
truncates toward zero; tdiv() does the same.
"""

# { PWM duty permille, wheel speed 0.1 km/h }, measured with the wheel off the ground
CAL = [(445, 55), (620, 114), (790, 176), (1000, 256)]
DMIN, DMAX = 100, 1000          # CFG_PWM_DUTY_MIN/MAX_PERMILLE
DEADBAND = 30                   # CFG_THROTTLE_DEADBAND_PERMILLE
OUT_ZERO = 5                    # CFG_OUTPUT_ZERO_PERMILLE
SPEED_MIN, SPEED_MAX = 10, 26   # CFG_MAX_SPEED_MIN/MAX_KMH


def tdiv(a, b):
    """C-style integer division (truncation toward zero)."""
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


def lerp(x, x0, x1, y0, y1):
    num = (x - x0) * (y1 - y0)
    den = x1 - x0
    half = den // 2 if num >= 0 else -(den // 2)
    return y0 + tdiv(num + half, den)


def duty_for_speed(dkmh):
    i = 0
    while i + 2 < len(CAL) and dkmh > CAL[i + 1][1]:
        i += 1
    d = lerp(dkmh, CAL[i][1], CAL[i + 1][1], CAL[i][0], CAL[i + 1][0])
    return min(max(d, DMIN), DMAX)


def output_cap(max_kmh):
    duty = duty_for_speed(max_kmh * 10)
    span = DMAX - DMIN
    cap = ((duty - DMIN) * 1000 + span // 2) // span
    return min(cap, 1000)


def apply_deadband(demand):
    if demand <= DEADBAND:
        return 0
    return (demand - DEADBAND) * 1000 // (1000 - DEADBAND)


def output_to_duty(out):
    if out < OUT_ZERO:
        return 0
    return DMIN + out * (DMAX - DMIN) // 1000


def steady_duty(throttle_permille, max_kmh):
    """PWM duty (permille) after the ramp has settled, governor inactive (SCALE mode)."""
    target = apply_deadband(throttle_permille) * output_cap(max_kmh) // 1000
    return output_to_duty(target)


def zero_speed_duty():
    """Duty (permille, float) where the first calibration segment reaches 0 km/h."""
    (d0, v0), (d1, v1) = CAL[0], CAL[1]
    return d0 - v0 * (d1 - d0) / (v1 - v0)


if __name__ == "__main__":
    for k in (10, 15, 20, 26):
        print(k, "km/h: duty", duty_for_speed(k * 10), "cap", output_cap(k),
              "full-throttle duty", steady_duty(1000, k))
    print("zero-speed duty (extrapolated) %.1f permille" % zero_speed_duty())
    print("example: demand 600 after deadband, 15 km/h ->",
          600 * output_cap(15) // 1000, output_to_duty(600 * output_cap(15) // 1000))
