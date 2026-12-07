#include "config.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace
{
    // Relative to the game directory, which is the working directory. Under MO2 the
    // virtual file system resolves this to whichever mod provides the file.
    constexpr auto kIniPath = "Data/SKSE/Plugins/DragonSense.ini"sv;
    constexpr auto kSection = "dragons"sv;

    std::mutex       g_mutex;
    Config::Settings g_settings;

    std::string_view Trim(std::string_view a_text)
    {
        constexpr auto kSpace = " \t\r\n"sv;
        const auto     first = a_text.find_first_not_of(kSpace);
        if (first == std::string_view::npos) {
            return {};
        }
        const auto last = a_text.find_last_not_of(kSpace);
        return a_text.substr(first, last - first + 1);
    }

    std::string Lower(std::string_view a_text)
    {
        std::string out{ a_text };
        std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return out;
    }

    std::string_view StripBom(std::string_view a_text)
    {
        return a_text.starts_with("\xEF\xBB\xBF"sv) ? a_text.substr(3) : a_text;
    }

    // One parsed line: the section it sits in, and its key if it is a key=value line.
    struct Line
    {
        std::string section;
        std::string key;  // lower case; empty for comments, blanks and headers
        std::string value;
    };

    Line ParseLine(std::string_view a_raw, std::string& a_section)
    {
        const auto text = Trim(StripBom(a_raw));
        if (text.empty() || text.front() == ';' || text.front() == '#') {
            return { a_section, {}, {} };
        }
        if (text.front() == '[') {
            const auto close = text.find(']');
            a_section = Lower(Trim(text.substr(1, close == std::string_view::npos ? std::string_view::npos : close - 1)));
            return { a_section, {}, {} };
        }

        const auto eq = text.find('=');
        if (eq == std::string_view::npos) {
            return { a_section, {}, {} };
        }

        auto value = text.substr(eq + 1);
        if (const auto comment = value.find(';'); comment != std::string_view::npos) {
            value = value.substr(0, comment);
        }
        return { a_section, Lower(Trim(text.substr(0, eq))), std::string{ Trim(value) } };
    }

    std::vector<std::string> ReadLines()
    {
        std::vector<std::string> lines;
        std::ifstream            file{ std::filesystem::path{ kIniPath } };
        for (std::string line; std::getline(file, line);) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines.push_back(std::move(line));
        }
        return lines;
    }

    template <class T>
    std::optional<T> ParseNumber(const std::string& a_text)
    {
        T          value{};
        const auto end = a_text.data() + a_text.size();
        const auto [ptr, ec] = std::from_chars(a_text.data(), end, value);
        if (ec != std::errc{} || ptr != end) {
            return std::nullopt;
        }
        return value;
    }

    template <class T>
    void Read(const std::unordered_map<std::string, std::string>& a_values,
              std::string_view a_key, T& a_out, T a_min, T a_max)
    {
        const auto it = a_values.find(Lower(a_key));
        if (it == a_values.end()) {
            logger::info("config: {} not set, using {}", a_key, a_out);
            return;
        }

        const auto parsed = ParseNumber<T>(it->second);
        if (!parsed) {
            logger::warn("config: {} = '{}' is not a number, using {}", a_key, it->second, a_out);
            return;
        }

        const T clamped = std::clamp(*parsed, a_min, a_max);
        if (clamped != *parsed) {
            logger::warn("config: {} = {} is outside {}-{}, clamped to {}", a_key, *parsed, a_min, a_max, clamped);
        } else {
            logger::info("config: {} = {}", a_key, clamped);
        }
        a_out = clamped;
    }

    // "Very close" is a band inside the audible range; past it the setting would mark
    // every audible roar near.
    void Clamp(Config::Settings& a_s)
    {
        using namespace Config;
        a_s.maxRoarDistance = std::clamp(a_s.maxRoarDistance, kMaxRoarDistanceMin, kMaxRoarDistanceMax);
        a_s.veryCloseDistance = std::clamp(a_s.veryCloseDistance, kVeryCloseMin, kVeryCloseMax);
        a_s.veryCloseDistance = std::min(a_s.veryCloseDistance, a_s.maxRoarDistance);
        a_s.narrateChance = std::clamp(a_s.narrateChance, kNarrateChanceMin, kNarrateChanceMax);
        a_s.nearCooldownSeconds = std::clamp(a_s.nearCooldownSeconds, kCooldownMin, kCooldownMax);
        a_s.distantCooldownSeconds = std::clamp(a_s.distantCooldownSeconds, kCooldownMin, kCooldownMax);
    }

    std::string Format(float a_value)
    {
        // Shortest text that round-trips, so 34000 stays "34000" and 0.2 stays "0.2".
        char       buffer[32];
        const auto [ptr, ec] = std::to_chars(buffer, buffer + sizeof(buffer), a_value);
        return ec == std::errc{} ? std::string{ buffer, ptr } : std::to_string(a_value);
    }
}

namespace Config
{
    void Load()
    {
        if (!std::filesystem::exists(std::filesystem::path{ kIniPath })) {
            logger::info("config: {} not found, using defaults", kIniPath);
            return;
        }

        std::unordered_map<std::string, std::string> values;
        std::string                                  section;
        for (const auto& raw : ReadLines()) {
            auto line = ParseLine(raw, section);
            if (!line.key.empty()) {
                values[line.section + "." + line.key] = std::move(line.value);
            }
        }

        Settings s;
        Read(values, "dragons.fMaxRoarDistance", s.maxRoarDistance, kMaxRoarDistanceMin, kMaxRoarDistanceMax);
        Read(values, "dragons.fVeryCloseDistance", s.veryCloseDistance, kVeryCloseMin, kVeryCloseMax);
        Read(values, "dragons.fNarrateChance", s.narrateChance, kNarrateChanceMin, kNarrateChanceMax);
        Read(values, "dragons.iNearCooldownSeconds", s.nearCooldownSeconds, kCooldownMin, kCooldownMax);
        Read(values, "dragons.iDistantCooldownSeconds", s.distantCooldownSeconds, kCooldownMin, kCooldownMax);

        if (s.veryCloseDistance > s.maxRoarDistance) {
            logger::warn("config: fVeryCloseDistance {} exceeds fMaxRoarDistance {}, lowered to match",
                         s.veryCloseDistance,
                         s.maxRoarDistance);
        }
        Clamp(s);

        std::scoped_lock lock{ g_mutex };
        g_settings = s;
    }

    Settings Get()
    {
        std::scoped_lock lock{ g_mutex };
        return g_settings;
    }

    void Set(Settings a_settings)
    {
        Clamp(a_settings);
        std::scoped_lock lock{ g_mutex };
        g_settings = a_settings;
    }

    bool Save()
    {
        const auto s = Get();

        // Key (lower case) -> the spelling and value to write.
        std::vector<std::pair<std::string, std::string>> pending = {
            { "fMaxRoarDistance", Format(s.maxRoarDistance) },
            { "fVeryCloseDistance", Format(s.veryCloseDistance) },
            { "fNarrateChance", Format(s.narrateChance) },
            { "iNearCooldownSeconds", std::to_string(s.nearCooldownSeconds) },
            { "iDistantCooldownSeconds", std::to_string(s.distantCooldownSeconds) },
        };

        // Rewrite value lines in place so the file's comments survive; keys the file
        // lacks are added to its [Dragons] section, or a new one.
        auto        lines = ReadLines();
        std::string section;
        std::size_t sectionEnd = std::string::npos;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const auto line = ParseLine(lines[i], section);
            if (section == kSection) {
                sectionEnd = i + 1;
            }
            if (line.section != kSection || line.key.empty()) {
                continue;
            }
            const auto it = std::ranges::find_if(pending, [&](const auto& p) { return Lower(p.first) == line.key; });
            if (it != pending.end()) {
                lines[i] = it->first + "=" + it->second;
                pending.erase(it);
            }
        }

        if (!pending.empty()) {
            std::vector<std::string> added;
            if (sectionEnd == std::string::npos) {
                if (!lines.empty()) {
                    lines.emplace_back();
                }
                lines.emplace_back("[Dragons]");
                sectionEnd = lines.size();
            }
            for (const auto& [key, value] : pending) {
                added.push_back(key + "=" + value);
            }
            lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(sectionEnd), added.begin(), added.end());
        }

        std::ostringstream out;
        for (const auto& line : lines) {
            out << line << "\r\n";
        }

        std::ofstream file{ std::filesystem::path{ kIniPath }, std::ios::binary | std::ios::trunc };
        if (!file || !(file << out.str())) {
            logger::warn("config: could not write {}", kIniPath);
            return false;
        }

        logger::info("config: saved to {} (max {} near {} narrate {} cooldowns {}s/{}s)",
                     kIniPath,
                     s.maxRoarDistance,
                     s.veryCloseDistance,
                     s.narrateChance,
                     s.nearCooldownSeconds,
                     s.distantCooldownSeconds);
        return true;
    }
}
