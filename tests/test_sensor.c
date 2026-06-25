#include "sensor.h"
#include "test_framework.h"

static void test_adc_conversion(void) {
    /* 0 counts -> -40.000 C (the offset). */
    CHECK_EQ_INT(-40000, sensor_adc_to_millicelsius(0));

    /* 4095 counts -> (4095*80)/1000 - 40000 = 327 - 40000 = -39673 mC. */
    CHECK_EQ_INT(-39673, sensor_adc_to_millicelsius(4095));

    /* Monotonic: more counts -> higher temperature. */
    CHECK(sensor_adc_to_millicelsius(2000) > sensor_adc_to_millicelsius(1000));
}

static void test_filter_basic_average(void) {
    sensor_filter_t f;
    sensor_filter_init(&f, 4);

    CHECK_EQ_INT(0, sensor_filter_value(&f)); /* no samples yet */

    CHECK_EQ_INT(10, sensor_filter_push(&f, 10)); /* avg(10)        */
    CHECK_EQ_INT(15, sensor_filter_push(&f, 20)); /* avg(10,20)     */
    CHECK_EQ_INT(20, sensor_filter_push(&f, 30)); /* avg(10,20,30)  */
    CHECK_EQ_INT(25, sensor_filter_push(&f, 40)); /* avg(10..40)    */

    /* Window full at 4: the 10 falls out, avg(20,30,40,50) = 35. */
    CHECK_EQ_INT(35, sensor_filter_push(&f, 50));
}

static void test_filter_window_clamping(void) {
    sensor_filter_t f;
    sensor_filter_init(&f, 0); /* clamps to 1 */
    CHECK_EQ_INT(1, f.window);

    sensor_filter_init(&f, 250); /* clamps to FILTER_MAX_WINDOW */
    CHECK_EQ_INT(FILTER_MAX_WINDOW, f.window);
}

static void test_threshold(void) {
    CHECK(sensor_over_threshold(85000, 85000));  /* equal -> true  */
    CHECK(sensor_over_threshold(90000, 85000));  /* above -> true  */
    CHECK(!sensor_over_threshold(84999, 85000)); /* below -> false */
}

int main(void) {
    RUN_TEST(test_adc_conversion);
    RUN_TEST(test_filter_basic_average);
    RUN_TEST(test_filter_window_clamping);
    RUN_TEST(test_threshold);
    return TEST_REPORT();
}
