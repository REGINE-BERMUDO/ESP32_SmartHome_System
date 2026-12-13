#pragma once

// The relay is active low.
constexpr int relayLevel(bool powerOn)
{
    return powerOn ? 0 : 1;
}
