#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"
#include "dht.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "ssd1306.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <cstdio>

static const char *TAG = "multisensor";

static ssd1306_handle_t oled = nullptr;

static SemaphoreHandle_t oledMutex = nullptr;

static float oledTemperature = 0;
static float oledHumidity = 0;
static int oledLight = -1;
static bool dhtAvailable = false;

static void initOLED()
{
    i2c_master_bus_config_t config{};

    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = GPIO_NUM_21;
    config.scl_io_num = GPIO_NUM_22;
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = 7;
    config.flags.enable_internal_pullup = true;

    i2c_master_bus_handle_t bus = nullptr;

    esp_err_t err = i2c_new_master_bus(&config, &bus);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "I2C bus failed: %s",
                 esp_err_to_name(err));
        return;
    }

    ssd1306_config_t oledConfig{};

    oledConfig.bus = SSD1306_I2C;
    oledConfig.width = 128;
    oledConfig.height = 64;
    oledConfig.iface.i2c.port = I2C_NUM_0;
    oledConfig.iface.i2c.addr = 0x3C;
    oledConfig.iface.i2c.rst_gpio = GPIO_NUM_NC;

    err = ssd1306_new_i2c(&oledConfig, &oled);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "OLED initialization failed: %s",
                 esp_err_to_name(err));
        oled = nullptr;
        return;
    }

    err = ssd1306_clear(oled);

    if (err == ESP_OK)
        err = ssd1306_draw_text(
            oled, 0, 0, "Hello ESP32!", true);

    if (err == ESP_OK)
        err = ssd1306_display(oled);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "OLED display failed: %s",
                 esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "OLED initialized successfully");
    oledMutex = xSemaphoreCreateMutex();

    if (oledMutex == nullptr)
    {
        ESP_LOGE(TAG, "Failed to create OLED mutex");
    }
}

static void refreshOLED()
{
    char tempText[24];
    char humText[24];
    char lightText[24];

    if (dhtAvailable)
    {
        snprintf(tempText, sizeof(tempText),
                 "Temp : %.1f C", oledTemperature);

        snprintf(humText, sizeof(humText),
                 "Hum  : %.1f %%", oledHumidity);
    }
    else
    {
        snprintf(tempText, sizeof(tempText),
                 "Temp : -- C");

        snprintf(humText, sizeof(humText),
                 "Hum  : -- %%");
    }

    snprintf(lightText, sizeof(lightText),
             "Light: %s",
             oledLight < 0 ? "WAITING" :
             (oledLight == 0 ? "BRIGHT" : "DARK"));

    esp_err_t err = ssd1306_clear(oled);

    if (err == ESP_OK)
        err = ssd1306_draw_text(
            oled, 0, 0, "MULTISENSOR", true);

    if (err == ESP_OK)
        err = ssd1306_draw_line(
            oled, 0, 11, 127, 11, true);

    if (err == ESP_OK)
        err = ssd1306_draw_text(
            oled, 0, 18, tempText, true);

    if (err == ESP_OK)
        err = ssd1306_draw_text(
            oled, 0, 32, humText, true);

    if (err == ESP_OK)
        err = ssd1306_draw_text(
            oled, 0, 46, lightText, true);

    if (err == ESP_OK)
        err = ssd1306_display(oled);

    if (err != ESP_OK)
    {
        ESP_LOGW(TAG, "OLED refresh failed: %s",
                 esp_err_to_name(err));
    }
}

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
        if (oled != nullptr && oledMutex != nullptr)
        {
        if (xSemaphoreTake(oledMutex, portMAX_DELAY) == pdTRUE)
            {
            oledLight = level;

            refreshOLED();

            xSemaphoreGive(oledMutex);
            }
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
            if (oled != nullptr && oledMutex != nullptr)
            {
                if (xSemaphoreTake(oledMutex, portMAX_DELAY) == pdTRUE)
                {
                    oledTemperature = temperature;
                    oledHumidity = humidity;
                    dhtAvailable = true;

                    refreshOLED();

                    xSemaphoreGive(oledMutex);
                }
            }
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

    initOLED();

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