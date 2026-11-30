#include "esp_log.h"
#include "AppDriver.hpp"

static const char *TAG = "multisensor";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Multisensor firmware starting");

    app::AppDriver driver;
    driver.init();
}