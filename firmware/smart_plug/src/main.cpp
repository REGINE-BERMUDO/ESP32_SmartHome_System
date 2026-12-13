#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"
#include "Relay.hpp"
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_rmaker_standard_types.h"
#include "esp_rmaker_standard_params.h"
#include "esp_rmaker_schedule.h"
#include "esp_rmaker_time_sync.h"
#include "esp_rmaker_scenes.h"
#include "esp_rmaker_ota.h"

static const char *TAG = "smart_plug";

namespace
{
    // RainMaker keeps a pointer to this object, so it must stay alive
    // after app_main() returns. That is why it is not a local variable.
   class PlugNode : public app::AppNode
{
public:
    PlugNode()
        : AppNode("Smart Plug Node", "Smart Plug",
                  "Plug", ESP_RMAKER_DEVICE_PLUG)
    {
    }

protected:
    esp_err_t defineDevice(esp_rmaker_device_t *device) override
    {
        m_power = esp_rmaker_power_param_create("Power", false);

        if (m_power == nullptr)
            return ESP_FAIL;

        ESP_ERROR_CHECK(esp_rmaker_device_add_param(device, m_power));
        ESP_ERROR_CHECK(esp_rmaker_device_assign_primary_param(device, m_power));

        return esp_rmaker_device_add_cb(device, writeCallback, nullptr);
    }

private:
    esp_rmaker_param_t *m_power = nullptr;

    static esp_err_t writeCallback(
        const esp_rmaker_device_t *device,
        const esp_rmaker_param_t *param,
        const esp_rmaker_param_val_t val,
        void *priv_data,
        esp_rmaker_write_ctx_t *ctx)
    {
        auto *self = static_cast<PlugNode *>(
            static_cast<app::AppNode *>(priv_data));

        if (param != self->m_power)
            return ESP_ERR_NOT_SUPPORTED;

        bool power = val.val.b;

        esp_err_t err = gpio_set_level(GPIO_NUM_26, relayLevel(power));

        if (err != ESP_OK)
            return err;

        ESP_LOGI(TAG, "Plug: %s", power ? "ON" : "OFF");

        return esp_rmaker_param_update_and_report(param, val);
    }
};

PlugNode app_node;
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Smart Plug firmware starting");

    ESP_ERROR_CHECK(gpio_reset_pin(GPIO_NUM_26));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_26, relayLevel(false)));
    ESP_ERROR_CHECK(gpio_set_direction(GPIO_NUM_26, GPIO_MODE_OUTPUT));

    app::AppDriver driver;
    driver.init();
    ESP_ERROR_CHECK(esp_rmaker_time_set_timezone("Asia/Manila"));
    ESP_LOGI(TAG, "Timezone configured: Asia/Manila");
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    ESP_LOGI(TAG, "Wi-Fi power saving disabled");

        esp_err_t err = app_node.init();
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Node init failed: %s", esp_err_to_name(err));
            return;
        }

        err = esp_rmaker_schedule_enable();

        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Schedule enable failed: %s",
                esp_err_to_name(err));
                return;
        }

        ESP_LOGI(TAG, "RainMaker scheduling enabled");

        err = esp_rmaker_scenes_enable();

        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Scenes enable failed: %s",
                    esp_err_to_name(err));
            return;
        }

        ESP_LOGI(TAG, "RainMaker scenes enabled");

        // Enable native topic-based OTA before starting RainMaker.
        err = esp_rmaker_ota_enable_default();
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "OTA enable failed: %s", esp_err_to_name(err));
            return;
        }
        ESP_LOGI(TAG, "RainMaker OTA enabled");

        // Start the RainMaker agent first, then the Wi-Fi connection.
    // driver.start() blocks until Wi-Fi is connected. On the first boot
    // it runs BLE provisioning and prints a QR code in the serial monitor.
    err = app_node.start();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Node start failed: %s", esp_err_to_name(err));
        return;
    }

    err = driver.start();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Network start failed: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "Smart Plug connected");
}
