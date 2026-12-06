#pragma once

#include <atomic>
#include <string>

namespace app
{
    // Common RainMaker node used by both boards.
    // This first version only stores the names; RainMaker is added later.
    class AppNode
    {
    public:
        AppNode(const char *node_name, const char *node_type,
                const char *device_name, const char *device_type);
        virtual ~AppNode() = default;

        // Later steps give RainMaker a pointer to this object,
        // so copying it must not be allowed.
        AppNode(const AppNode &) = delete;
        AppNode &operator=(const AppNode &) = delete;

        // True while the MQTT connection to RainMaker is up.
        bool isConnected() const { return m_connected.load(); }

    private:
        std::string m_node_name;
        std::string m_node_type;
        std::string m_device_name;
        std::string m_device_type;
        std::atomic<bool> m_connected{false};
    };
}