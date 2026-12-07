#pragma once

#include <chrono>
#include <string>

namespace DragonRoar
{
    // Builds the roar record table and installs the sound-record hook.
    // Must run at kDataLoaded: the form arrays do not exist before it.
    void OnDataLoaded();

    // The most recent roar the plugin judged, for the settings page.
    struct LastRoar
    {
        bool                                  seen{ false };
        float                                 distance{ -1.0f };  // nearest dragon; negative if none found
        std::string                           outcome;
        std::chrono::steady_clock::time_point when{};
    };

    // Safe from any thread.
    LastRoar GetLastRoar();
}
