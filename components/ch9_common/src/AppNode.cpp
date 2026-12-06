#include "AppNode.hpp"

#include "esp_log.h"
#include "esp_rmaker_core.h"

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
       //Register before the node exists, so no early event is missed.
       esp_err_t err = esp_event_handler_register(RMAKER_EVENT, ESP_EVENT_ANY_ID, &AppNode::eventHandler, this);
       if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Register RMAKER_EVENT failed: %s", esp_err_to_name(err));
            return err;
        }
        
        ESP_LOGI(TAG, "RainMaker event handler registered");
        return ESP_OK;
    }

    void AppNode::eventHandler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
    {
        (void)arg;
        (void)event_data;

        if (event_base != RMAKER_EVENT)
        {
            return;
        }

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
}
