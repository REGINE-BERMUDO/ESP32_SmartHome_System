#pragma once

constexpr bool validClimate(float temperature, float humidity)
{
    return temperature >= 0 && temperature <= 50 && humidity >= 20 && humidity <= 90;
}
