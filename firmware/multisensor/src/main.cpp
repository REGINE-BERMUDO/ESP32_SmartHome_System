#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"
#include "dht.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "multisensor";

static void sensorTask(void *arg)
{
    float humidity = 0;
    float temperature = 0;

    while (true)
    {
        esp_err_t err = dht_read_float_data(
            DHT_TYPE_DHT11,
            GPIO_NUM_17,
            &humidity,
            &temperature);

        if (err == ESP_OK && temperature >= 0 && temperature <= 50 && humidity >= 20 && humidity <= 90)
        {
            ESP_LOGI(TAG, "Temperature: %.1f C | Humidity: %.1f%%",
                     temperature, humidity);
        }
        else
        {
            ESP_LOGW(TAG, "Invalid DHT11 reading: %s",
                    esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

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

    if (xTaskCreate(sensorTask, "sensor_task",
                4096, nullptr, 5, nullptr) != pdPASS)
{
    ESP_LOGE(TAG, "Failed to create sensor task");
}
}