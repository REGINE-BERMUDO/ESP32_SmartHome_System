#include "AppDriver.hpp"

#include "esp_log.h"
#include "nvs_flash.h"
#include "app_network.h"

namespace app
{
    static const char *TAG = "AppDriver";

    void AppDriver::init()
    {
        // NVS must be ready first: Wi-Fi settings are stored there.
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

        // Creates the default event loop and network interface,
        // starts the Wi-Fi stack and the provisioning manager.
        app_network_init();
        ESP_LOGI(TAG, "Network stack initialized");
    }

    esp_err_t AppDriver::start()
    {
        ESP_LOGI(TAG, "Starting network (provisioning or connect)");

        esp_err_t err = app_network_start(POP_TYPE_MAC);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Network start failed: %s", esp_err_to_name(err));
        }

        return err;
    }
}