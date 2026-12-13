#include <unity.h>
#include "Climate.hpp"

void setUp() {}
void tearDown() {}

static void test_accepts_typical_reading()
{
    TEST_ASSERT_TRUE(validClimate(25, 55));
}

static void test_accepts_lower_limits()
{
    TEST_ASSERT_TRUE(validClimate(0, 20));
}

static void test_accepts_upper_limits()
{
    TEST_ASSERT_TRUE(validClimate(50, 90));
}

static void test_rejects_low_temperature()
{
    TEST_ASSERT_FALSE(validClimate(-0.1f, 55));
}

static void test_rejects_high_temperature()
{
    TEST_ASSERT_FALSE(validClimate(50.1f, 55));
}

static void test_rejects_low_humidity()
{
    TEST_ASSERT_FALSE(validClimate(25, 19.9f));
}

static void test_rejects_high_humidity()
{
    TEST_ASSERT_FALSE(validClimate(25, 90.1f));
}

extern "C" void app_main()
{
    UNITY_BEGIN();
    RUN_TEST(test_accepts_typical_reading);
    RUN_TEST(test_accepts_lower_limits);
    RUN_TEST(test_accepts_upper_limits);
    RUN_TEST(test_rejects_low_temperature);
    RUN_TEST(test_rejects_high_temperature);
    RUN_TEST(test_rejects_low_humidity);
    RUN_TEST(test_rejects_high_humidity);
    UNITY_END();
}
