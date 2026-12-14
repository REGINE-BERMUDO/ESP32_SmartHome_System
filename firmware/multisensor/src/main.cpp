#include "esp_log.h"
#include "AppDriver.hpp"
#include "AppNode.hpp"
#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_types.h"
#include "dht.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "ssd1306.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <cstdio>
#include <ctime>

static const char *TAG = "multisensor";

static ssd1306_handle_t oled = nullptr;

static SemaphoreHandle_t oledMutex = nullptr;
static SemaphoreHandle_t cloudMutex = nullptr;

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

static void reportLight(int level);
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
            reportLight(level);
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

static void reportDHT(float temperature, float humidity);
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
            reportDHT(temperature, humidity);
            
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
            if (err != ESP_OK)
                ESP_LOGW(TAG, "DHT11 read failed: %s", esp_err_to_name(err));
            else
                ESP_LOGW(TAG, "DHT11 reading outside accepted range: %.1f C, %.1f%%",
                         temperature, humidity);
        }

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

namespace
{
    class MultisensorNode : public app::AppNode
    {
    public:
        MultisensorNode()
            : AppNode(
                "Multisensor Node",
                "Multisensor",
                "Multisensor",
                ESP_RMAKER_DEVICE_TEMP_SENSOR)
        {
        }
    void reportClimate(float temperature, float humidity)
{
    if (!isConnected())
        return;

    esp_err_t err = esp_rmaker_param_update(
        m_temperature, esp_rmaker_float(temperature));

    if (err == ESP_OK)
        err = esp_rmaker_param_update(
            m_humidity, esp_rmaker_float(humidity));

    // Voice queries use the sample time to reject old cloud readings.
    if (err == ESP_OK)
        err = esp_rmaker_param_update(
            m_readingTime, esp_rmaker_int(static_cast<int>(std::time(nullptr))));

    if (err == ESP_OK && m_lightLevel >= 0)
    {
        err = esp_rmaker_param_update(
            m_light,
            esp_rmaker_str(
                m_lightLevel == 0 ? "BRIGHT" : "DARK"));
    }

    if (err == ESP_OK)
        err = esp_rmaker_report_updated_params();

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Climate report requested (cloud delivery unconfirmed)");
    }
    else
    {
        ESP_LOGW(TAG, "Climate parameter update/report API failed: %s",
                 esp_err_to_name(err));
    }
}

    void reportLightStatus(int level)
    {
        m_lightLevel = level;

        if (!isConnected())
            return;

        esp_err_t err = esp_rmaker_param_update_and_report(
            m_light,
            esp_rmaker_str(level == 0 ? "BRIGHT" : "DARK"));

        if (err == ESP_OK)
        {
            ESP_LOGI(TAG, "Light report requested (cloud delivery unconfirmed): %s",
                 level == 0 ? "BRIGHT" : "DARK");
        }
        else
        {
            ESP_LOGW(TAG, "Light parameter update/report API failed: %s",
                 esp_err_to_name(err));
        }
    }
    protected:
        esp_err_t defineDevice(
            esp_rmaker_device_t *device) override
        {
            m_temperature = esp_rmaker_param_create(
                "Temperature",
                ESP_RMAKER_PARAM_TEMPERATURE,
                esp_rmaker_float(-1.0f),
                PROP_FLAG_READ);

            m_humidity = esp_rmaker_param_create(
                "Humidity",
                "esp.param.humidity",
                esp_rmaker_float(-1.0f),
                PROP_FLAG_READ);

            m_light = esp_rmaker_param_create(
                "Light Status",
                nullptr,
                esp_rmaker_str("WAITING"),
                PROP_FLAG_READ);

            m_readingTime = esp_rmaker_param_create(
                "Reading Time", nullptr, esp_rmaker_int(0), PROP_FLAG_READ);

            if (!m_temperature || !m_humidity || !m_light || !m_readingTime)
            {
                return ESP_ERR_NO_MEM;
            }

            ESP_ERROR_CHECK(esp_rmaker_param_add_ui_type(
                m_temperature, ESP_RMAKER_UI_TEXT));

            ESP_ERROR_CHECK(esp_rmaker_param_add_ui_type(
                m_humidity, ESP_RMAKER_UI_TEXT));

            ESP_ERROR_CHECK(esp_rmaker_param_add_ui_type(
                m_light, ESP_RMAKER_UI_TEXT));

            ESP_ERROR_CHECK(esp_rmaker_device_add_param(
                device, m_temperature));

            ESP_ERROR_CHECK(esp_rmaker_device_add_param(
                device, m_humidity));

            ESP_ERROR_CHECK(esp_rmaker_device_add_param(
                device, m_light));

            ESP_ERROR_CHECK(esp_rmaker_device_add_param(
                device, m_readingTime));

            ESP_ERROR_CHECK(esp_rmaker_device_assign_primary_param(
                device, m_temperature));

            ESP_LOGI(TAG, "Sensor parameters registered");

            return ESP_OK;
        }

    private:
        esp_rmaker_param_t *m_temperature = nullptr;
        esp_rmaker_param_t *m_humidity = nullptr;
        esp_rmaker_param_t *m_light = nullptr;
        esp_rmaker_param_t *m_readingTime = nullptr;
        int m_lightLevel = -1;
    };

    MultisensorNode app_node;
}

static void reportLight(int level)
{
    if (cloudMutex == nullptr)
        return;

    if (xSemaphoreTake(cloudMutex, portMAX_DELAY) == pdTRUE)
    {
        app_node.reportLightStatus(level);

        xSemaphoreGive(cloudMutex);
    }
}

static void reportDHT(float temperature, float humidity)
{
    static TickType_t lastReport = 0;
    static bool attempted = false;

    if (!app_node.isConnected())
    {
        attempted = false;
        return;
    }

    TickType_t now = xTaskGetTickCount();

    if (!attempted ||
        (now - lastReport) >= pdMS_TO_TICKS(6000))
    {
        lastReport = now;
        attempted = true;

        if (cloudMutex != nullptr &&
            xSemaphoreTake(cloudMutex, portMAX_DELAY) == pdTRUE)
        {
            app_node.reportClimate(temperature, humidity);

            xSemaphoreGive(cloudMutex);
        }
    }
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Multisensor firmware starting");

    initOLED();

    cloudMutex = xSemaphoreCreateMutex();

    if (cloudMutex == nullptr)
    {
        ESP_LOGE(TAG, "Failed to create cloud mutex");
    }

    app::AppDriver driver;
    driver.init();
    ESP_ERROR_CHECK(app_node.init());
    // Register OTA before starting the RainMaker agent.
    ESP_ERROR_CHECK(esp_rmaker_ota_enable_default());
    ESP_LOGI(TAG, "RainMaker OTA enabled");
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
