#include "AppNode.hpp"

#include "esp_log.h"
#include "esp_rmaker_core.h"
#include "esp_rmaker_common_events.h"

namespace app
{
    static const char *TAG = "AppNode";

    AppNode::AppNode(const char *node_name, const char *node_type,
                     const char *device_name, const char *device_type)
        : m_node_name(node_name),
          m_node_type(node_type),
          m_device_name(device_name),
          m_device_type(device_type ? device_type : "")
    {
    }

    esp_err_t AppNode::init()
    {
        // Register before the node exists, so no early event is missed.
        esp_err_t err = esp_event_handler_register(
            RMAKER_EVENT, ESP_EVENT_ANY_ID, &AppNode::eventHandler, this);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Register RMAKER_EVENT failed: %s", esp_err_to_name(err));
            return err;
        }

        // MQTT connected/disconnected events come in the common event group.
        err = esp_event_handler_register(
            RMAKER_COMMON_EVENT, ESP_EVENT_ANY_ID, &AppNode::eventHandler, this);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Register RMAKER_COMMON_EVENT failed: %s", esp_err_to_name(err));
            return err;
        }

                ESP_LOGI(TAG, "RainMaker event handlers registered");

        // Create the node. Time sync is needed later for schedules.
        esp_rmaker_config_t config{};
        config.enable_time_sync = true;

        m_node = esp_rmaker_node_init(&config, m_node_name.c_str(), m_node_type.c_str());
        if (m_node == nullptr)
        {
            ESP_LOGE(TAG, "esp_rmaker_node_init failed");
            return ESP_FAIL;
        }

        ESP_LOGI(TAG, "Node '%s' created", m_node_name.c_str());
        return ESP_OK;
    }

    void AppNode::eventHandler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
    {
        (void)event_data;
        AppNode *self = static_cast<AppNode *>(arg);

        if (event_base == RMAKER_EVENT)
        {
            switch (event_id)
            {
            case RMAKER_EVENT_INIT_DONE:
                ESP_LOGI(TAG, "RainMaker initialised");
                break;
            case RMAKER_EVENT_STARTED:
                ESP_LOGI(TAG, "RainMaker started");
                break;
            case RMAKER_EVENT_CLAIM_STARTED:
                ESP_LOGI(TAG, "Claiming started");
                break;
            case RMAKER_EVENT_CLAIM_SUCCESSFUL:
                ESP_LOGI(TAG, "Claiming successful");
                break;
            case RMAKER_EVENT_CLAIM_FAILED:
                ESP_LOGE(TAG, "Claiming failed");
                break;
            case RMAKER_EVENT_USER_NODE_MAPPING_DONE:
                ESP_LOGI(TAG, "User-node mapping done");
                break;
            default:
                ESP_LOGD(TAG, "RainMaker event %d", static_cast<int>(event_id));
                break;
            }
        }
        else if (event_base == RMAKER_COMMON_EVENT)
        {
            switch (event_id)
            {
            case RMAKER_MQTT_EVENT_CONNECTED:
                self->m_connected = true;
                ESP_LOGI(TAG, "MQTT connected");
                break;
            case RMAKER_MQTT_EVENT_DISCONNECTED:
                self->m_connected = false;
                ESP_LOGW(TAG, "MQTT disconnected");
                break;
            default:
                ESP_LOGD(TAG, "Common event %d", static_cast<int>(event_id));
                break;
            }
        }
    }
}