#pragma once

#include <chrono>

// Settings read from Data/SKSE/Plugins/DragonSense.ini at kDataLoaded, and changed live
// from the SKSE Menu Framework page when that is installed. A missing file or key keeps
// the default; an out-of-range value is clamped and the clamp is logged.
namespace Config
{
    struct Settings
    {
        // Beyond this no roar is raised, fight or not. The default sits just inside
        // where the engine itself fades the roar out (SOMStereoRadDragonRoar40960 is
        // silent at 35626, SOMMono40960 at 40960).
        float maxRoarDistance{ 34000.0f };

        // Within this a roar is "near" even out of combat.
        float veryCloseDistance{ 2000.0f };

        // Share of roars delivered as a narration NPCs react to now; the rest are
        // stored silently as remembered events.
        float narrateChance{ 0.2f };

        int nearCooldownSeconds{ 120 };
        int distantCooldownSeconds{ 180 };

        std::chrono::seconds NearCooldown() const { return std::chrono::seconds{ nearCooldownSeconds }; }
        std::chrono::seconds DistantCooldown() const { return std::chrono::seconds{ distantCooldownSeconds }; }
    };

    // Valid ranges. The INI comments and the menu sliders use the same numbers.
    inline constexpr float kMaxRoarDistanceMin = 2000.0f;
    inline constexpr float kMaxRoarDistanceMax = 40960.0f;  // SOMMono40960: silent beyond this
    inline constexpr float kVeryCloseMin = 500.0f;
    inline constexpr float kVeryCloseMax = 10000.0f;
    inline constexpr float kNarrateChanceMin = 0.0f;
    inline constexpr float kNarrateChanceMax = 1.0f;
    inline constexpr int   kCooldownMin = 0;
    inline constexpr int   kCooldownMax = 3600;

    // Reads the INI. Call once, at kDataLoaded.
    void Load();

    // A snapshot; safe from any thread.
    Settings Get();

    // Clamps and applies new settings at once. Safe from any thread.
    void Set(Settings a_settings);

    // Writes the current settings back to the INI, keeping its comments.
    // Returns false if the file could not be written.
    bool Save();
}
