#include "AppNode.hpp"

namespace app
{
    AppNode::AppNode(const char *node_name, const char *node_type,
                     const char *device_name, const char *device_type)
        : m_node_name(node_name),
          m_node_type(node_type),
          m_device_name(device_name),
          m_device_type(device_type ? device_type : "")
    {
    }
}