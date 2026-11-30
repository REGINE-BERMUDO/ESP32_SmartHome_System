#include "AppDriver.hpp"

#include "esp_log.h"
#include "nvs_flash.h"

namespace app
{
    static const char *TAG = "AppDriver";

    void AppDriver::init()
    {
        esp_err_t err = nvs_flash_init();

        if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
            err == ESP_ERR_NVS_NEW_VERSION_FOUND)
        {
            ESP_LOGW(TAG, "Erasing NVS flash...");
            ESP_ERROR_CHECK(nvs_flash_erase());
            err = nvs_flash_init();
        }

        ESP_ERROR_CHECK(err);

        ESP_LOGI(TAG, "NVS initialized successfully");
    }
}