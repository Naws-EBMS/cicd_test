/*
 * main.c — the thin "hardware layer" firmware.
 *
 * In a real product this would talk to an ADC peripheral over registers. Here
 * we fake the reading so the firmware links and builds in CI without any board.
 * The important point: all the *logic* lives in lib/sensor.c, which is shared
 * with the host unit tests. The firmware just wires hardware I/O to that logic.
 */
#include "sensor.h"

/* Pretend ADC peripheral register (an address that exists in our RAM map). */
static volatile uint16_t fake_adc_register = 2048;

static uint16_t adc_read(void) { return fake_adc_register; }

/* Pretend GPIO: set an alarm LED. Kept as a function so the optimiser can't
 * discard our logic, which would make the .elf uninteresting to inspect. */
static volatile int alarm_led;
static void         set_alarm_led(int on) { alarm_led = on; }

int main(void) {
    sensor_filter_t filter;
    sensor_filter_init(&filter, 8);

    const int32_t threshold_mC = 85000; /* 85.000 C */

    for (;;) {
        uint16_t counts = adc_read();
        int32_t  temp_mC = sensor_adc_to_millicelsius(counts);
        int32_t  avg_mC = sensor_filter_push(&filter, temp_mC);

        set_alarm_led(sensor_over_threshold(avg_mC, threshold_mC));
    }
    return 0;
}
