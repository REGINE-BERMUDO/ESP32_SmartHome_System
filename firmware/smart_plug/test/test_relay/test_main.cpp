#include <unity.h>
#include "Relay.hpp"

void setUp() {}
void tearDown() {}

static void test_power_on_drives_low()
{
    TEST_ASSERT_EQUAL_INT(0, relayLevel(true));
}

static void test_power_off_drives_high()
{
    TEST_ASSERT_EQUAL_INT(1, relayLevel(false));
}

extern "C" void app_main()
{
    UNITY_BEGIN();
    RUN_TEST(test_power_on_drives_low);
    RUN_TEST(test_power_off_drives_high);
    UNITY_END();
}
