#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"

static const char *TAG = "multisensor";

namespace
{
    app::AppNode app_node(
        "Multisensor Node",
        "Multisensor",
        "Multisensor",
        nullptr);
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Multisensor firmware starting");

    app::AppDriver driver;
    driver.init();
    ESP_ERROR_CHECK(app_node.init());
    ESP_ERROR_CHECK(app_node.start());
    ESP_ERROR_CHECK(driver.start());

    ESP_LOGI(TAG, "Multisensor connected");
}