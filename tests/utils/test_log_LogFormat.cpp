#include "utils/log/LogFormat.h"
#include "utils/log/LogManager.h"

#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <string>

namespace lg = swish::util::log;

TEST_CASE("format_line: plain has no escape codes", "[log]") {
    REQUIRE(lg::format_line(lg::Style::plain, lg::Level::info, "GPU", "hi") == "[GPU] hi");
}

TEST_CASE("format_line: ansi wraps in the channel color and resets", "[log]") {
    REQUIRE(lg::format_line(lg::Style::ansi, lg::Level::info, "GPU", "hi") == "\x1b[35m[GPU] hi\x1b[0m");
    REQUIRE(lg::format_line(lg::Style::ansi, lg::Level::info, "camera", "x") == "\x1b[36m[camera] x\x1b[0m");
}

TEST_CASE("format_line: error and warn override the channel color", "[log]") {
    REQUIRE(lg::format_line(lg::Style::ansi, lg::Level::error, "GPU", "x") == "\x1b[31m[GPU] x\x1b[0m");
    REQUIRE(lg::format_line(lg::Style::ansi, lg::Level::warn, "GPU", "x") == "\x1b[33m[GPU] x\x1b[0m");
}

TEST_CASE("format_line: unknown channel, empty message and brackets survive", "[log]") {
    REQUIRE(lg::format_line(lg::Style::ansi, lg::Level::info, "zzz", "x") == "\x1b[0m[zzz] x\x1b[0m");
    REQUIRE(lg::format_line(lg::Style::plain, lg::Level::info, "a", "") == "[a] ");
    REQUIRE(lg::format_line(lg::Style::plain, lg::Level::info, "a", "[x]") == "[a] [x]");
}

TEST_CASE("LogManager writes the plain line to a file", "[log]") {
    const auto path = std::filesystem::temp_directory_path() / "swish_log_test.log";
    std::filesystem::remove(path);
    {
        lg::LogManager m;
        m.add_output(lg::FileFactory{path, lg::Style::plain});
        m.channel("GPU").info("passes=", 21);
    }  // the manager is destroyed here, so the file is closed and flushed
    std::ifstream in(path);
    std::string   line;
    std::getline(in, line);
    REQUIRE(line == "[GPU] passes=21");
    std::filesystem::remove(path);
}

TEST_CASE("Logger with no manager does nothing", "[log]") {
    lg::Logger none;
    none.info("nobody is listening");  // must not crash
    SUCCEED();
}

TEST_CASE("weather uses bright blue", "[log]") {
    REQUIRE(lg::format_line(lg::Style::ansi, lg::Level::info, "weather", "x") == "\x1b[94m[weather] x\x1b[0m");
}
