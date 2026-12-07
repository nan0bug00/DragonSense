#include "bats_moment.h"
#include "config.h"
#include "dragon_roar.h"
#include "menu.h"
#include "skyrimnet_bridge.h"
#include "world_events.h"

#include <mutex>

namespace
{
    constexpr auto kPluginName = "DragonSense"sv;
    constexpr auto kPluginVersion = std::string_view{ DRAGONSENSE_VERSION };

    std::once_flag g_roarOnce;

    void InitializeLog()
    {
        auto path = SKSE::log::log_directory();
        if (!path) {
            SKSE::stl::report_and_fail("Failed to find standard logging directory"sv);
        }

        *path /= std::format("{}.log", kPluginName);

        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));

        log->set_level(spdlog::level::info);
        log->flush_on(spdlog::level::info);

        spdlog::set_default_logger(std::move(log));
        spdlog::set_pattern("[%H:%M:%S:%e] %v"s);
    }

    void ProbeSkyrimNet(std::string_view a_phase)
    {
        logger::info("--- SkyrimNet probe: {} ---", a_phase);

        const auto diagnostics = SkyrimNetBridge::Resolve();
        if (!diagnostics.resolved) {
            logger::warn("probe: SkyrimNet.dll not found");
            return;
        }

        logger::info("probe: API v{}", diagnostics.version);
        logger::info("probe: registerEvent={} addWorldKnowledge={} memoryReadyFn={} formToUuid={} actorName={}",
                     diagnostics.registerEvent,
                     diagnostics.addWorldKnowledge,
                     diagnostics.memoryReadyFn,
                     diagnostics.formToUuid,
                     diagnostics.actorName);
        logger::info("probe: memory system ready = {}", SkyrimNetBridge::MemorySystemReady());

        std::uint64_t uuid = 0;
        const auto    name = SkyrimNetBridge::ActorNameForForm(0x14, &uuid);
        logger::info("probe: player uuid = {} name = '{}'", uuid, name);
    }

    void OnMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) {
            return;
        }

        // Forms exist here, but no save is loaded yet.
        if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
            ProbeSkyrimNet("kDataLoaded");

            std::call_once(g_roarOnce, [] {
                Config::Load();
                Menu::Register();
                DragonRoar::OnDataLoaded();
                WorldEvents::OnDataLoaded();
                BatsMoment::OnDataLoaded();
            });
        }

        // SkyrimNet keeps event schemas in its DLL, not in the save, so they are
        // lost on every load and have to be re-registered. This message arrives on
        // the main thread with the Papyrus VM up, which is what the dispatch needs;
        // at kDataLoaded the SkyrimNetApi script is not bound yet.
        if (a_msg->type == SKSE::MessagingInterface::kNewGame ||
            a_msg->type == SKSE::MessagingInterface::kPostLoadGame) {
            ProbeSkyrimNet("save loaded");
            BatsMoment::OnLoad();

            const bool dragonSchema = SkyrimNetBridge::RegisterEventSchema(
                SkyrimNetBridge::kDragonEventType,
                "DragonSense: Dragons",
                "A dragon's roar heard near the player, raised by the DragonSense plugin.",
                R"([{"name":"kind","type":0,"required":true,"description":"roar_near or roar_distant."},)"
                R"({"name":"mode","type":0,"required":true,"description":"narrate or remember."}])",
                R"({"recent_events":"Dragon event: {{kind}}","raw":"{{kind}}",)"
                R"("compact":"{{kind}}","verbose":"Dragon event: {{kind}}"})");

            const bool worldSchema = SkyrimNetBridge::RegisterEventSchema(
                SkyrimNetBridge::kWorldEventType,
                "DragonSense: World moments",
                "A one-off world moment near the player, raised by the DragonSense plugin.",
                R"([{"name":"kind","type":0,"required":true,"description":"greybeard_call, bleakfalls_bats or ustengrav_pillars."},)"
                R"({"name":"mode","type":0,"required":true,"description":"narrate."}])",
                R"({"recent_events":"World event: {{kind}}","raw":"{{kind}}",)"
                R"("compact":"{{kind}}","verbose":"World event: {{kind}}"})");

            logger::info("event schema registration dispatched: dragon = {}, world = {}", dragonSchema, worldSchema);
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    InitializeLog();

    logger::info("{} v{} loading", kPluginName, kPluginVersion);

    SKSE::Init(a_skse, false);  // false: we installed our own logger above

    if (a_skse->IsEditor()) {
        logger::error("refusing to load in the Creation Kit");
        return false;
    }

    const auto* messaging = SKSE::GetMessagingInterface();
    if (!messaging || !messaging->RegisterListener(OnMessage)) {
        logger::error("failed to register the messaging listener");
        return false;
    }

    logger::info("{} loaded; waiting for kDataLoaded", kPluginName);
    return true;
}
