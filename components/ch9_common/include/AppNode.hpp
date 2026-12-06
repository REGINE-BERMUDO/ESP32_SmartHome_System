#pragma once

#include <atomic>
#include <string>

#include "esp_err.h"
#include "esp_event.h"
#include "esp_rmaker_core.h"

namespace app
{
    // Common RainMaker node used by both boards.
    class AppNode
    {
    public:
        AppNode(const char *node_name, const char *node_type,
                const char *device_name, const char *device_type);
        virtual ~AppNode() = default;

        AppNode(const AppNode &) = delete;
        AppNode &operator=(const AppNode &) = delete;

        // Registers for RainMaker events and creates the RainMaker node.
        esp_err_t init();
        
        // Starts the RainMaker agent. Call after init(), and before
        // AppDriver::start() (the Wi-Fi connection).
        esp_err_t start();


        // True while the MQTT connection to RainMaker is up.
        bool isConnected() const { return m_connected.load(); }

    protected:
        // Board-specific classes override this to add their own
        // parameters (for example the plug's power switch).
        virtual esp_err_t defineDevice(esp_rmaker_device_t *device);

        esp_rmaker_node_t *m_node = nullptr;
        esp_rmaker_device_t *m_device = nullptr;

    private:
        static void eventHandler(void *arg, esp_event_base_t event_base,
                                 int32_t event_id, void *event_data);

        std::string m_node_name;
        std::string m_node_type;
        std::string m_device_name;
        std::string m_device_type;
        std::atomic<bool> m_connected{false};
    };
}