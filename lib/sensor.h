/*
 * sensor.h — portable sensor logic (NO hardware dependencies).
 *
 * Everything here is pure C with integer/fixed-point math. That is deliberate:
 * because it touches no registers, no peripherals and no floating point, it can
 * be compiled and unit-tested on a normal PC (a GitHub Actions runner) AND
 * cross-compiled into the firmware. This "portable core + thin hardware layer"
 * split is the single most important trick for testable embedded software.
 */
#ifndef SENSOR_H
#define SENSOR_H

#include <stdbool.h>
#include <stdint.h>

/* Maximum window size for the moving-average filter. */
#define FILTER_MAX_WINDOW 16

/*
 * Convert a raw ADC reading into temperature in milli-degrees Celsius.
 *
 * Model: a linear sensor on a 12-bit ADC (0..4095 counts).
 *   temperature_mC = (counts * slope_uC_per_count) / 1000 + offset_mC
 *
 * Using milli-degrees keeps everything in integers (no floats on the MCU).
 */
int32_t sensor_adc_to_millicelsius(uint16_t counts);

/* Moving-average (boxcar) filter over the last `window` samples. */
typedef struct {
    int32_t samples[FILTER_MAX_WINDOW];
    uint8_t window; /* number of samples averaged (1..FILTER_MAX_WINDOW) */
    uint8_t count;  /* how many valid samples we have so far            */
    uint8_t head;   /* next write position                              */
    int64_t sum;    /* running sum, wide enough to avoid overflow       */
} sensor_filter_t;

/* Initialise the filter. A window of 0 or >MAX is clamped into range. */
void sensor_filter_init(sensor_filter_t *f, uint8_t window);

/* Push a new sample and return the current average. */
int32_t sensor_filter_push(sensor_filter_t *f, int32_t sample);

/* Current average without pushing. Returns 0 if no samples yet. */
int32_t sensor_filter_value(const sensor_filter_t *f);

/* True if temperature is at or above the alarm threshold. */
bool sensor_over_threshold(int32_t temp_mC, int32_t threshold_mC);

#endif /* SENSOR_H */
