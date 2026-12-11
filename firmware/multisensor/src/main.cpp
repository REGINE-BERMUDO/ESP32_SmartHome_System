#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"
#include "dht.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "multisensor";

static TaskHandle_t ldrTaskHandle = nullptr;

static void ldrISR(void *arg)
{
    BaseType_t taskWoken = pdFALSE;

    vTaskNotifyGiveFromISR(ldrTaskHandle, &taskWoken);

    if (taskWoken == pdTRUE)
        portYIELD_FROM_ISR();
}

static void ldrTask(void *arg)
{
    int previousLevel = -1;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        // Wait for the LDR signal to stabilize.
        while (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)) != 0)
        {
        }
        int level = gpio_get_level(GPIO_NUM_34);

        if (level != previousLevel)
        {
            ESP_LOGI(TAG, "Light status: %s",
                        level == 0 ? "BRIGHT" : "DARK");
            previousLevel = level;
        }
    }
}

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

    gpio_config_t ldrConfig{};
    ldrConfig.pin_bit_mask = (1ULL << GPIO_NUM_34);
    ldrConfig.mode = GPIO_MODE_INPUT;
    ldrConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    ldrConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    ldrConfig.intr_type = GPIO_INTR_ANYEDGE;

    ESP_ERROR_CHECK(gpio_config(&ldrConfig));

    if (xTaskCreate(ldrTask, "ldr_task", 4096,
            nullptr, 5, &ldrTaskHandle) != pdPASS)
    {
        ESP_LOGE(TAG, "Failed to create LDR task");
        return;
    }

    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(
    GPIO_NUM_34, ldrISR, nullptr));

    xTaskNotifyGive(ldrTaskHandle);

    if (xTaskCreate(sensorTask, "sensor_task",
                4096, nullptr, 5, nullptr) != pdPASS)
{
    ESP_LOGE(TAG, "Failed to create sensor task");
}
}