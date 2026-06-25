#include "sensor.h"

/* Calibration constants for our imaginary linear sensor. */
#define SLOPE_UC_PER_COUNT 80 /* micro-degrees C per ADC count */
#define OFFSET_MC (-40000)    /* -40.000 C at 0 counts        */

int32_t sensor_adc_to_millicelsius(uint16_t counts) {
    /* (counts * 80 uC) / 1000 -> milli-C, then add the offset. */
    int32_t scaled_mC = ((int32_t)counts * SLOPE_UC_PER_COUNT) / 1000;
    return scaled_mC + OFFSET_MC;
}

void sensor_filter_init(sensor_filter_t *f, uint8_t window) {
    if (window == 0) {
        window = 1;
    }
    if (window > FILTER_MAX_WINDOW) {
        window = FILTER_MAX_WINDOW;
    }
    f->window = window;
    f->count = 0;
    f->head = 0;
    f->sum = 0;
    for (uint8_t i = 0; i < FILTER_MAX_WINDOW; i++) {
        f->samples[i] = 0;
    }
}

int32_t sensor_filter_push(sensor_filter_t *f, int32_t sample) {
    if (f->count == f->window) {
        /* Buffer full: subtract the value we are about to overwrite. */
        f->sum -= f->samples[f->head];
    } else {
        f->count++;
    }
    f->samples[f->head] = sample;
    f->sum += sample;
    f->head = (uint8_t)((f->head + 1) % f->window);

    return sensor_filter_value(f);
}

int32_t sensor_filter_value(const sensor_filter_t *f) {
    if (f->count == 0) {
        return 0;
    }
    return (int32_t)(f->sum / f->count);
}

bool sensor_over_threshold(int32_t temp_mC, int32_t threshold_mC) {
    return temp_mC >= threshold_mC;
}
