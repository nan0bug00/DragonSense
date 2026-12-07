// The in-game settings page, through SKSE Menu Framework when it is installed.
//
// The framework is a soft dependency: its header resolves the DLL at runtime, so
// without it this page is simply not registered and DragonSense.ini is the only way
// to change settings. Changes made here take effect at once; Save writes them back
// to the INI so they survive a restart.

#include "menu.h"

#include "config.h"
#include "dragon_roar.h"

#include "SKSEMenuFramework.h"

#include <chrono>

namespace
{
    // The page's working copy. Only the render thread touches it.
    Config::Settings g_edit;
    bool             g_loaded = false;
    bool             g_dirty = false;  // differs from what was last saved
    const char*      g_saveMessage = nullptr;

    void Tooltip(const char* a_text)
    {
        if (ImGuiMCP::IsItemHovered()) {
            ImGuiMCP::SetTooltip("%s", a_text);
        }
    }

    void __stdcall RenderPage()
    {
        using namespace ImGuiMCP;

        if (!g_loaded) {
            g_edit = Config::Get();
            g_loaded = true;
        }

        bool changed = false;

        SeparatorText("Dragon roars");
        TextWrapped("Changes apply immediately. Press Save to keep them after you restart the game.");

        changed |= SliderFloat("Maximum distance", &g_edit.maxRoarDistance,
                               Config::kMaxRoarDistanceMin, Config::kMaxRoarDistanceMax, "%.0f units");
        Tooltip("How far away the nearest dragon may be for its roar to reach your NPCs.\n"
                "The game fades a roar to silence at about 35600-40960 units.\n"
                "Default: 34000. About 4096 units to one exterior cell.");

        const float veryCloseMax = std::min(Config::kVeryCloseMax, g_edit.maxRoarDistance);
        changed |= SliderFloat("Always-near distance", &g_edit.veryCloseDistance,
                               Config::kVeryCloseMin, veryCloseMax, "%.0f units");
        Tooltip("Within this distance a roar counts as near even when the dragon is not fighting.\n"
                "A dragon in combat is always near. Default: 2000.");

        changed |= SliderFloat("React-now chance", &g_edit.narrateChance,
                               Config::kNarrateChanceMin, Config::kNarrateChanceMax, "%.2f");
        Tooltip("Share of roars that NPCs react to on the spot.\n"
                "The rest are stored quietly for NPCs to remember later. Default: 0.20.");

        changed |= SliderInt("Near cooldown", &g_edit.nearCooldownSeconds,
                             Config::kCooldownMin, Config::kCooldownMax, "%d s");
        Tooltip("Minimum seconds between two near roar events. Default: 120.");

        changed |= SliderInt("Distant cooldown", &g_edit.distantCooldownSeconds,
                             Config::kCooldownMin, Config::kCooldownMax, "%d s");
        Tooltip("Minimum seconds between two distant roar events. Default: 180.");

        if (changed) {
            Config::Set(g_edit);
            g_edit = Config::Get();  // take back any clamping
            g_dirty = true;
            g_saveMessage = nullptr;
        }

        BeginDisabled(!g_dirty);
        if (Button("Save")) {
            g_saveMessage = Config::Save() ? "Saved to DragonSense.ini." : "Could not write DragonSense.ini; see DragonSense.log.";
            g_dirty = false;
        }
        EndDisabled();
        SameLine();
        if (Button("Reset to defaults")) {
            g_edit = Config::Settings{};
            Config::Set(g_edit);
            g_dirty = true;
            g_saveMessage = nullptr;
        }
        if (g_saveMessage) {
            SameLine();
            TextDisabled("%s", g_saveMessage);
        }

        SeparatorText("Last roar");
        const auto last = DragonRoar::GetLastRoar();
        if (!last.seen) {
            TextDisabled("No roar heard since the game started.");
        } else {
            const auto ago = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - last.when).count();
            if (last.distance >= 0.0f) {
                Text("Nearest dragon: %.0f units", last.distance);
            } else {
                Text("Nearest dragon: not found");
            }
            TextWrapped("Result: %s", last.outcome.c_str());
            TextDisabled("%lld s ago", static_cast<long long>(ago));
        }
    }
}

namespace Menu
{
    void Register()
    {
        if (!SKSEMenuFramework::IsInstalled()) {
            logger::info("SKSE Menu Framework not installed; settings via DragonSense.ini only");
            return;
        }

        SKSEMenuFramework::SetSection("DragonSense");
        SKSEMenuFramework::AddSectionItem("Settings", RenderPage);
        logger::info("settings page registered with SKSE Menu Framework");
    }
}
