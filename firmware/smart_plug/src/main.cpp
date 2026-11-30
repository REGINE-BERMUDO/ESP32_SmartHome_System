#include "esp_log.h"
#include "AppDriver.hpp"

static const char *TAG = "smart_plug";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Smart Plug firmware starting");

    app::AppDriver driver;
    driver.init();
}