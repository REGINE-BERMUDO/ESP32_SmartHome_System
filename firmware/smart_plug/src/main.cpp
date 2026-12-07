#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"

static const char *TAG = "smart_plug";

namespace
{
    // RainMaker keeps a pointer to this object, so it must stay alive
    // after app_main() returns. That is why it is not a local variable.
    app::AppNode app_node("Smart Plug Node", "Smart Plug", "Plug", nullptr);
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Smart Plug firmware starting");

    app::AppDriver driver;
    driver.init();

        esp_err_t err = app_node.init();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Node init failed: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "Node initialized (not started yet)");
}