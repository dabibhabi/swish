#pragma once

// Purpose : turn (level, channel, message) into one log line, plain or with ANSI colors. Pure: no I/O.
// Units   : none.
// Example : format_line(Style::ansi, Level::info, "GPU", "hi") -> "\x1b[35m[GPU] hi\x1b[0m"
// See also: LogManager.h
// Test    : tests/utils/test_log_LogFormat.cpp

#include <array>
#include <string>
#include <string_view>

namespace swish::util::log {
enum class Level { debug, info, warn, error };
enum class Style { plain, ansi };

// Full escape sequences (ESC [ n m); typed, scoped constants instead of macros.
inline constexpr std::string_view kRed        = "\x1b[31m";
inline constexpr std::string_view kGreen      = "\x1b[32m";
inline constexpr std::string_view kYellow     = "\x1b[33m";
inline constexpr std::string_view kBlue       = "\x1b[34m";
inline constexpr std::string_view kMagenta    = "\x1b[35m";
inline constexpr std::string_view kCyan       = "\x1b[36m";
inline constexpr std::string_view kBrightBlue = "\x1b[94m";
inline constexpr std::string_view kGray       = "\x1b[90m";
inline constexpr std::string_view kReset      = "\x1b[0m";

struct ChannelInfo {
    std::string_view name;
    std::string_view color;
};

inline constexpr std::array<ChannelInfo, 5> kChannels{{
    {"GPU", kMagenta},
    {"camera", kCyan},
    {"corridor", kGreen},
    {"render", kBlue},
    {"weather", kBrightBlue},
}};

constexpr std::string_view channel_color(std::string_view name) {
    for (const ChannelInfo& c : kChannels)
        if (c.name == name) return c.color;
    return kReset;  // unknown channel: terminal default
}

// Empty = no override, fall back to the channel color.
constexpr std::string_view level_color(Level level) {
    switch (level) {
        case Level::error:
            return kRed;
        case Level::warn:
            return kYellow;
        case Level::debug:
            return kGray;
        default:
            return {};
    }
}

inline std::string format_line(Style style, Level level, std::string_view channel, std::string_view message) {
    std::string line;
    line += '[';
    line += channel;
    line += "] ";
    line += message;
    if (style == Style::plain) return line;

    std::string_view color = level_color(level);
    if (color.empty()) color = channel_color(channel);
    std::string out;
    out += color;
    out += line;
    out += kReset;
    return out;
}

}  // namespace swish::util::log
