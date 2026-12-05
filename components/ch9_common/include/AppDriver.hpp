#pragma once

#include "esp_err.h"

namespace app
{
    class AppDriver
    {
    public:
        // Initializes NVS, then the Wi-Fi stack and provisioning manager.
        void init();

        // Starts provisioning, or connects to the saved Wi-Fi network.
        // Blocks until the network is connected.
        esp_err_t start();
    };
}