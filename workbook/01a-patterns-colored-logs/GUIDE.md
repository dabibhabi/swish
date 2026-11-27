# 01a guide: colored logs, step by step

*Largely AI-generated (Claude), 2026-11-27. The new log code in steps 1-2 was compiled and run on its own in a scratch folder (zero warnings with `-Wall -Wextra -Wpedantic`). The edits to existing Swish files in steps 3-7 were **not** built or run.*

This is the rushed version of [task 01a](README.md): the same abstract factory + log manager design, with the extras cut
so you finish in one sitting. Your own notes go in [notes/](notes/notes.md).

**How to use this page:** do one step, tick its boxes, run its **Test** and only then start the next step. If a
test fails, fix it before moving on. Every step leaves the app working, so you can stop after any step.

## What you are building

```
App owns one LogManager
   ├─ output 1: ConsoleFactory  -> colored text on screen (only on a real terminal, off with NO_COLOR)
   └─ output 2: FileFactory     -> the same colored text in ~/.cache/swish/swish.log  (view with less -R)

code calls:  m_log.channel("camera").info("chase")
             └─ channel = what kind of log it is (picks the color)
```

## The colors (your decisions, already made)

| Channel (kind of log) | Color | ANSI code | What goes in it | Where it comes from today |
|---|---|---|---|---|
| `GPU` | magenta | `35` | GPU profiler startup and warnings | `GpuProfiler.cpp` |
| `camera` | cyan | `36` | camera mode changes (key `C`) | `App.cpp` |
| `corridor` | green | `32` | road and corridor build lines | `AppInit.cpp` (6 lines) |
| `render` | blue | `34` | time of day (`T`), render scale (`F3`), the "logging to" line | `AppInput.cpp`, `AppInit.cpp` |
| `weather` | bright blue | `94` | weather preset (`G`), wiper mode (`V`) | `App.cpp` |

Level colors **override** the channel color, so a problem is always easy to spot: **error = red `31`**, **warning = yellow `33`**,
**debug = grey `90`**, info = the channel color.

**Deliberately not converted now** (leave their `std::cout` / `std::cerr` alone, do them later):

| Left alone | Why |
|---|---|
| `ModelManager.cpp` (8 lines) | Long multi-part lines in the scene layer; no logger plumbed there yet |
| `CarConfig.cpp`, `FrameCapture.cpp`, `IBLManager.cpp`, `Renderer_Frame.cpp` | Need a logger handed down through the renderer; do one at a time later |
| `Device.cpp`, `Swapchain.cpp`, `VulkanContext.cpp` (`Validation:`) | Created before the manager exists, or called from a Vulkan callback |
| `[lab]` line in `AppInit.cpp` | Debug-only lab mode, not worth a channel |

## Step 0: see a color with no code (2 minutes)

- [ ] Run this in your terminal and see a magenta word, then normal text:

```fish
printf '\x1b[35mhello\x1b[0m world\n'
```

- [ ] Run it without the reset code and see the rest of the line stay magenta, then type `reset` to fix your terminal:

```fish
printf '\x1b[35mhello world\n'
```

**What you learned:** a color is just text: `ESC [ 35 m` turns magenta on and `ESC [ 0 m` turns it off. Forgetting
the off code is the most common bug.

**Test:** you saw both outputs. If you saw `\x1b[35m` printed literally, use `printf` as shown (not `echo`).

## Step 1: the pure formatter + its unit test

Goal: a function that makes one line, with no printing, so a test can check it exactly.

- [ ] Create the folder `src/utils/log/`.
- [ ] Create `src/utils/log/LogFormat.h` with exactly this:

```cpp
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

struct ChannelInfo {
    std::string_view name;
    std::string_view color;  // ANSI SGR number
};

// One row per kind of log: the single place a color is chosen.
inline constexpr std::array<ChannelInfo, 5> kChannels{{
    {"GPU", "35"},       // magenta
    {"camera", "36"},    // cyan
    {"corridor", "32"},  // green
    {"render", "34"},    // blue
    {"weather", "94"},   // bright blue
}};

constexpr std::string_view channel_color(std::string_view name) {
    for (const ChannelInfo& c : kChannels)
        if (c.name == name) return c.color;
    return "0";  // unknown channel: terminal default
}

// Errors, warnings and debug lines override the channel color so they stand out in any channel.
constexpr std::string_view level_color(Level level) {
    switch (level) {
        case Level::error: return "31";  // red
        case Level::warn:  return "33";  // yellow
        case Level::debug: return "90";  // grey
        default:           return {};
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
    std::string out = "\x1b[";
    out += color;
    out += 'm';
    out += line;
    out += "\x1b[0m";  // reset, or the rest of the terminal stays colored
    return out;
}

}  // namespace swish::util::log
```

- [ ] Create `tests/utils/test_log_LogFormat.cpp`:

```cpp
#include "utils/log/LogFormat.h"

#include <catch2/catch_test_macros.hpp>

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
```

- [ ] Register the test: in `tests/utils/CMakeLists.txt`, add `test_log_LogFormat.cpp` to the `add_executable(swish_utils_tests ...)` list, for example right after `test_io_AppPaths.cpp`.
- [ ] Close the running app, then build and run only your tests:

```fish
make test-debug
./build-debug/tests/utils/swish_utils_tests "[log]"
```

**Test:** the last line says `All tests passed (...)`. If it says `No test cases matched`, the CMake line is
missing. If a string comparison fails, Catch2 prints both strings: look for a missing `\x1b[0m`.

**Experiment (1 minute):** change `"35"` to `"31"` in `kChannels`, rerun the tests, and watch the GPU test fail with both strings shown. Change it back.

- [ ] Ticked: step 1 passes before I continue.

## Step 2: sinks, the factory family, and the manager

Goal: the other three headers. Still no change to the app. Each is header-only, as `src/utils/README.md` allows for light code.

- [ ] Create `src/utils/log/LogSinks.h`:

```cpp
#pragma once
// Purpose : where a finished log line goes (screen or file).
// See also: LogFactory.h, LogManager.h

#include "LogFormat.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>

namespace swish::util::log {

class ILogSink {
public:
    virtual ~ILogSink()                                       = default;
    virtual void write(std::string_view line, Level level) = 0;  // line has no trailing newline
};

class ConsoleSink final : public ILogSink {
public:
    // stderr for everything, so the screen and the file keep one order
    void write(std::string_view line, Level) override { std::cerr << line << '\n'; }
};

class FileSink final : public ILogSink {
public:
    explicit FileSink(const std::filesystem::path& path) : m_out(path, std::ios::app) {}
    void write(std::string_view line, Level level) override {
        m_out << line << '\n';
        if (level >= Level::warn) m_out.flush();  // keep warnings and errors if the app crashes
    }

private:
    std::ofstream m_out;
};

}  // namespace swish::util::log
```

- [ ] Create `src/utils/log/LogFactory.h` (this is the **abstract factory**: `ILogFactory` makes a matching formatter + sink):

```cpp
#pragma once
// Purpose : abstract factory: one factory per output makes the matching formatter + sink pair.
// See also: LogSinks.h, LogManager.h

#include "LogFormat.h"
#include "LogSinks.h"

#include <unistd.h>  // isatty (macOS and Linux)

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace swish::util::log {

class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;
    virtual std::string format(Level level, std::string_view channel, std::string_view message) const = 0;
};

class StyleFormatter final : public ILogFormatter {
public:
    explicit StyleFormatter(Style style) : m_style(style) {}
    std::string format(Level level, std::string_view channel, std::string_view message) const override {
        return format_line(m_style, level, channel, message);
    }

private:
    Style m_style;
};

// The family: a formatter and a sink that must match the destination.
class ILogFactory {
public:
    virtual ~ILogFactory()                                              = default;
    virtual std::unique_ptr<ILogFormatter> make_formatter() const = 0;
    virtual std::unique_ptr<ILogSink>      make_sink() const      = 0;
};

// Screen: colors only when stderr is a real terminal and NO_COLOR is not set.
class ConsoleFactory final : public ILogFactory {
public:
    std::unique_ptr<ILogFormatter> make_formatter() const override {
        const bool color = isatty(STDERR_FILENO) != 0 && std::getenv("NO_COLOR") == nullptr;
        return std::make_unique<StyleFormatter>(color ? Style::ansi : Style::plain);
    }
    std::unique_ptr<ILogSink> make_sink() const override { return std::make_unique<ConsoleSink>(); }
};

// File: Style::ansi keeps the same colors (view with `less -R`), Style::plain is readable anywhere.
class FileFactory final : public ILogFactory {
public:
    FileFactory(std::filesystem::path path, Style style) : m_path(std::move(path)), m_style(style) {}
    std::unique_ptr<ILogFormatter> make_formatter() const override { return std::make_unique<StyleFormatter>(m_style); }
    std::unique_ptr<ILogSink>      make_sink() const override { return std::make_unique<FileSink>(m_path); }

private:
    std::filesystem::path m_path;
    Style                 m_style;
};

}  // namespace swish::util::log
```

- [ ] Create `src/utils/log/LogManager.h`:

```cpp
#pragma once
// Purpose : owns the outputs and fans every message out to all of them. Subsystems get a small Logger handle.
// See also: LogFactory.h
// Test    : tests/utils/test_log_LogFormat.cpp (format only; the manager is checked by eye, see the guide)

#include "LogFactory.h"

#include <memory>
#include <mutex>
#include <sstream>
#include <string_view>
#include <vector>

namespace swish::util::log {

class LogManager;

// A cheap handle: "log into this manager, on this channel". A default Logger (no manager) does nothing.
struct Logger {
    LogManager*      mgr = nullptr;
    std::string_view channel;  // must be a string literal (it outlives everything)

    template <class... A> void debug(const A&... a) const { emit(Level::debug, a...); }
    template <class... A> void info(const A&... a) const { emit(Level::info, a...); }
    template <class... A> void warn(const A&... a) const { emit(Level::warn, a...); }
    template <class... A> void error(const A&... a) const { emit(Level::error, a...); }

private:
    template <class... A> void emit(Level level, const A&... a) const;
};

class LogManager {
public:
    void add_output(const ILogFactory& factory) { m_outputs.push_back({factory.make_formatter(), factory.make_sink()}); }

    void write(Level level, std::string_view channel, std::string_view message) {
        const std::lock_guard lock(m_mutex);  // one lock per message, so two threads never mix one line
        for (Output& o : m_outputs) o.sink->write(o.formatter->format(level, channel, message), level);
    }

    Logger channel(std::string_view name) { return Logger{this, name}; }

private:
    struct Output {
        std::unique_ptr<ILogFormatter> formatter;
        std::unique_ptr<ILogSink>      sink;
    };
    std::vector<Output> m_outputs;
    std::mutex          m_mutex;
};

template <class... A> void Logger::emit(Level level, const A&... a) const {
    if (mgr == nullptr) return;
    std::ostringstream text;
    (text << ... << a);  // same as the old `std::cout << a << b << c`
    mgr->write(level, channel, text.str());
}

}  // namespace swish::util::log
```

- [ ] Add one more test to `tests/utils/test_log_LogFormat.cpp`. First add these includes at the top, next to the existing ones:

```cpp
#include "utils/log/LogManager.h"

#include <filesystem>
#include <fstream>
#include <string>
```

then add at the bottom of the file:

```cpp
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
```

- [ ] Rebuild and run:

```fish
make test-debug
./build-debug/tests/utils/swish_utils_tests "[log]"
```

**Test:** `All tests passed`. A compile error pointing into `LogManager.h` usually means a typo copied from above:
compare it character by character.

**Why `ILogFactory` exists (say it out loud):** the formatter and sink must match their destination. The factory is the one
place that decides "screen -> colored if a terminal" and "file -> the style I was told". Callers just say
`add_output(SomeFactory)` and never name a formatter or a sink.

- [ ] Ticked: step 2 passes before I continue.

## Step 3: App owns the manager (no log lines converted yet)

Goal: the manager exists and prints one blue line, proving screen and file both work.

- [ ] In `src/core/App/App.h`, add the include with the other project includes (near line 10):

```cpp
#include "utils/log/LogManager.h"
```

- [ ] In `src/core/App/App.h`, add the member **just above** `std::unique_ptr<Window> m_window;` (around line 65). It must be declared before the things that log, so it is destroyed after them:

```cpp
    util::log::LogManager m_log;  // every log line goes through here (colors + swish.log)
```

- [ ] In `src/core/App/AppInit.cpp`, add `#include <filesystem>` with the other standard includes (`<iostream>` is around line 28).
- [ ] In `App::init()` in `AppInit.cpp`, add this as the **very first lines** of the function body (above the `#ifdef SWISH_DEBUG_UI` block at line 59):

```cpp
    const std::filesystem::path logPath = std::filesystem::path(util::paths::user_cache_dir()) / "swish.log";
    m_log.add_output(util::log::ConsoleFactory{});
    m_log.add_output(util::log::FileFactory{logPath, util::log::Style::ansi});
    m_log.channel("render").info("logging to ", logPath.string());
```

- [ ] Close the app, then `make debug`.

**Test:**
- [ ] A **blue** line `[render] logging to /home/arch/.cache/swish/swish.log` appears near the top of the output.
- [ ] `less -R ~/.cache/swish/swish.log` shows the same line, also in blue (press `q` to quit).
- [ ] `NO_COLOR=1 make debug` prints the line with no color.

If the colors look like `^[[34m` in the terminal, your terminal does not interpret them: kitty does, so check you are not inside a pager.

- [ ] Ticked: step 3 passes before I continue.

## Step 4: camera (cyan) and weather (bright blue)

Goal: the first converted lines. Open `src/core/App/App.cpp`, lines 62-76.

The rule for converting any `std::cout` line:
1. Replace `std::cout << "[tag] "` with `m_log.channel("<channel>").info(`.
2. Replace every ` << ` between pieces with `, `.
3. Delete `<< std::endl` and close with `);`. The manager adds the newline.

- [ ] Change `set_weather_preset`:

```cpp
// before
std::cout << "[weather] " << weather_preset_name(preset) << std::endl;
// after
m_log.channel("weather").info(weather_preset_name(preset));
```

- [ ] Change `set_wiper_mode` (same channel, so the prefix `wiper ` keeps the meaning):

```cpp
// before
std::cout << "[wiper] " << wiper_mode_name(mode) << std::endl;
// after
m_log.channel("weather").info("wiper ", wiper_mode_name(mode));
```

- [ ] Change `set_camera_mode`:

```cpp
// before
std::cout << "[camera] " << camera_mode_name(mode) << std::endl;
// after
m_log.channel("camera").info(camera_mode_name(mode));
```

- [ ] Close the app, `make debug`, run.

**Test:**
- [ ] Press **C**: a **cyan** `[camera] hood` line.
- [ ] Press **G**: a **bright blue** `[weather] ...` line. Press **V**: `[weather] wiper ...`.
- [ ] Those lines also appear in `less -R ~/.cache/swish/swish.log`.

A compile error `m_log was not declared` means the line is not inside an `App::` member function.

- [ ] Ticked: step 4 passes before I continue.

## Step 5: render (blue): time of day and render scale

`src/core/App/AppInput.cpp`, lines 98 and 107 (debug-only keys).

- [ ] Time of day:

```cpp
// before
std::cout << "[sky] time of day: " << time_of_day_name(static_cast<TimeOfDay>(dp.timeOfDay)) << std::endl;
// after
m_log.channel("render").info("time of day: ", time_of_day_name(static_cast<TimeOfDay>(dp.timeOfDay)));
```

- [ ] Render scale:

```cpp
// before
std::cout << "[ssaa] render scale " << dp.ssaaScale << "x" << std::endl;
// after
m_log.channel("render").info("render scale ", dp.ssaaScale, "x");
```

- [ ] `make debug`, run.

**Test:**
- [ ] Press **T**: blue `[render] time of day: ...`.
- [ ] Press **F3**: blue `[render] render scale 1.5x`.

Note the tag changed from `[sky]` / `[ssaa]` to `[render]`: that is the point of channels, one word per kind.

- [ ] Ticked: step 5 passes before I continue.

## Step 6: corridor (green): six lines in `AppInit.cpp`

Apply the same three-step rule from step 4 to each line. Find them with:

```fish
grep -n '\[corridor\]' src/core/App/AppInit.cpp
```

Line numbers shift as you edit; work top to bottom and use the search. The `info(` text no longer repeats `[corridor]`.

- [ ] **real LIE** (around line 156):

```cpp
m_log.channel("corridor").info("real LIE: ", ch.totalLength / 1609344.0, " mi compacted from ", ch.realLength / 1609344.0,
                               " mi (N = ", ch.compactionRadius / 1000.0, " m, c = ", ch.compactionFactor, "), ",
                               ch.stationCount, " stations, ", ch.landmarkCount, " landmark interchanges");
```

- [ ] **D4** (around line 217):

```cpp
m_log.channel("corridor").info("D4: ", m_corridor_alignment.crossings().size(), " OSM crossings -> ", br.size(),
                               " bridges (road over ", n[0], ", rail over ", n[1], ", LIE over ", n[2], "; steel ",
                               st[0], ", concrete ", st[1], ", stone ", st[2], ", through-girder ", st[3], ")");
```

- [ ] **D2** (around line 230):

```cpp
m_log.channel("corridor").info("D2: ", nw, " sound walls (", wall / 1e6, " km), ", nr, " W-beam runs, wide median ",
                               e.wide0 / 1e6, "..", e.wide1 / 1e6, " km");
```

- [ ] **D3** (around line 237):

```cpp
m_log.channel("corridor").info("D3: ", signs.gantries.size(), " gantries, ", signs.gores.size(), " gore signs, ",
                               signs.markers.size(), " mile markers");
```

- [ ] **N2a network** (around line 302):

```cpp
m_log.channel("corridor").info("N2a network: ", net.road_count() - 1, " roads, ", net.ramps().size(), " ramps, ",
                               ns.size(), " segments, ", nd, " draw calls (N2b work zones ", wzd, ")");
```

- [ ] **segments total** (around line 309):

```cpp
m_log.channel("corridor").info(segments.size(), " segments, ", corridorDraws, " draw calls");
```

- [ ] `make debug`, run.

**Test:**
- [ ] The startup shows several **green** `[corridor] ...` lines, with the same numbers as before the change (compare with your first-run notes).
- [ ] Do each line one at a time if you like: a typo in a long line is easier to find when only one line changed since the last build.
- [ ] If a line from the old code is missing: some are inside `#ifdef SWISH_DEBUG_UI` and only print in `make debug`.

- [ ] Ticked: step 6 passes before I continue.

## Step 7: GPU (magenta)

Goal: hand a `GPU` logger to the profiler. It lives inside the renderer, so it needs a little plumbing. Three small edits, all
gated by `SWISH_DEBUG_UI` (the profiler only exists in the debug build).

- [ ] `src/renderer/GpuProfiler/GpuProfiler.h`: inside the `#ifdef SWISH_DEBUG_UI` section, add the include with the others:

```cpp
#include "utils/log/LogManager.h"
```

- [ ] In the same file, add a setter in the `public:` section (next to `start_capture`) and the member in `private:` (next to `m_snap`):

```cpp
    void set_logger(const util::log::Logger& log) { m_log = log; }  // before init(); default = silent
```

```cpp
    util::log::Logger m_log;  // channel "GPU"; an empty Logger prints nothing
```

- [ ] `src/renderer/GpuProfiler/GpuProfiler.cpp`, the "unavailable" message (around line 41):

```cpp
// before
std::cerr << "[GpuProfiler] GPU timestamps unavailable (validBits=" << m_validBits << " period=" << m_periodNs
          << " ns, timestampComputeAndGraphics=" << (props.limits.timestampComputeAndGraphics ? "yes" : "no")
          << "); per-pass timing disabled\n";
// after (a warning, so it is yellow)
m_log.warn("timestamps unavailable (validBits=", m_validBits, " period=", m_periodNs, " ns, timestampComputeAndGraphics=",
           props.limits.timestampComputeAndGraphics ? "yes" : "no", "); per-pass timing disabled");
```

- [ ] The startup line (around line 56):

```cpp
// before
std::cerr << "[GpuProfiler] " << m_passCount << " passes, " << qi.queryCount << " timestamp queries, " << m_periodNs
          << " ns/tick, " << m_validBits << " valid bits, "
          << (m_sync2 ? "vkCmdWriteTimestamp2" : "vkCmdWriteTimestamp") << "\n";
// after
m_log.info(m_passCount, " passes, ", qi.queryCount, " timestamp queries, ", m_periodNs, " ns/tick, ", m_validBits,
           " valid bits, ", m_sync2 ? "vkCmdWriteTimestamp2" : "vkCmdWriteTimestamp");
```

- [ ] `src/renderer/Renderer/Renderer.h`: add right after `void init(Window& window);` (around line 74):

```cpp
#ifdef SWISH_DEBUG_UI
    void set_gpu_logger(const util::log::Logger& log) { m_gpuProfiler.set_logger(log); }  // call before init()
#endif
```

- [ ] `src/core/App/AppInit.cpp`, in `init_window_and_renderer()`, **between** `make_unique<Renderer>()` and `m_renderer->init(...)` (around line 94):

```cpp
    m_renderer = std::make_unique<Renderer>();
#ifdef SWISH_DEBUG_UI
    m_renderer->set_gpu_logger(m_log.channel("GPU"));
#endif
    m_renderer->init(*m_window);
```

- [ ] Close the app, `make debug`, run.

**Test:**
- [ ] A **magenta** `[GPU] 21 passes, 42 timestamp queries, ...` line at startup (the number of passes is the one you wrote down in task 01).
- [ ] It must appear **after** the blue `logging to` line (the manager must exist first).
- [ ] `make build` (release) still compiles: the GPU edits are all behind `SWISH_DEBUG_UI`.

**If the GPU line is missing:** you set the logger after `init()` ran, so the profiler printed into an empty `Logger`. The `set_gpu_logger` call must come before `init`.

- [ ] Ticked: step 7 passes before I continue.

## Step 8: the final checks

- [ ] **Colors:** one run shows magenta GPU, cyan camera (press `C`), green corridor, blue render, bright blue weather (press `G`). Take a screenshot and keep it in `notes/`.
- [ ] **File colors:** `less -R ~/.cache/swish/swish.log` shows the same colors as the screen.
- [ ] **Plain on a pipe:** `make debug 2>&1 | cat | head -20` shows no `^[[` codes.
- [ ] **NO_COLOR:** `NO_COLOR=1 make debug` shows no colors on screen. (The file keeps its colors; that is by design: it is the `ansi` file output.)
- [ ] **Red:** temporarily add `m_log.channel("camera").error("test error");` to `set_camera_mode`, press `C`, see a **red** line, then **remove it**.
- [ ] **Tests:** `make test` and `make test-debug` pass, including the `[log]` cases.
- [ ] **Release:** `make build` compiles and `make run` still prints the corridor lines (now through the manager).
- [ ] **Format:** `make format`, then `make format-check` exits 0.
- [ ] **Repo checks:** `make check` is clean (new files, no stray root files).
- [ ] **Changelog** (`CLAUDE.md` requires it for non-trivial changes): add a dated entry to `docs/changelog/2026-11.md`, then run `python3 scripts/changelog_index.py`. Skeleton:

```markdown
### 2026-11-27 — Added colored logs: LogManager, abstract factory outputs, five channels

Log lines now go through one `LogManager` that colors them per channel and also writes them to `swish.log`.

<details><summary>Technical summary</summary>

Motivation: all output was uncolored `std::cout` / `std::cerr`, so camera, GPU and corridor lines looked alike.
Fix: `src/utils/log/` (`LogFormat.h`, `LogSinks.h`, `LogFactory.h`, `LogManager.h`); `App` owns the manager; five channels converted.

| File | Change |
|---|---|
| `src/utils/log/*.h` | new: formatter, sinks, abstract factory, manager |
| `tests/utils/test_log_LogFormat.cpp` | new `[log]` tests |
| `src/core/App/*`, `GpuProfiler.*`, `Renderer.h` | converted lines, owner, logger plumbing |

Release output is the same text; colors only appear on a terminal, and a log file is now written to the user cache dir.

</details>
```

- [ ] **Docs:** in [`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md) §3.3.1, change "decided, not built yet" to "built" and write one line about what you learned.
- [ ] **Explain it out loud** in two sentences, no notes: "What does the abstract factory make, and why must those two things match?"
- [ ] Ticked 01a in the [workbook index](../README.md).

## When something goes wrong

| Symptom | Likely cause | Fix |
|---|---|---|
| `^[[35m` shows as text | not a color-aware terminal or a pager | run in kitty directly; for the file use `less -R` |
| Everything after a log line stays colored | the reset `\x1b[0m` is missing | check `format_line`; run `reset` |
| `m_log was not declared` | the line is not in an `App::` member | move the edit, or capture `this` in the lambda |
| `No test cases matched [log]` | the test file is not in `tests/utils/CMakeLists.txt` | add it to the list, rebuild |
| The GPU line never appears | logger set after `init()`, or release build | set it before `init`; use `make debug` |
| `swish.log` is empty | info lines are not flushed until exit; only warn/error flush at once | close the app, then read the file |
| A line shows `[GPU]` twice | you left the old `[GpuProfiler]` text in the message | remove the tag from the string |
| `make check` complains about a header | missing doc block | the four short comment blocks at the top of each header are enough |

## Shortcuts you took (so you can come back)

- Header-only classes in `utils/log/`, one theme per header, instead of the `Name/Name.{h,cpp}` pair rule for big components.
- One `FileFactory` with a style argument instead of separate `FileAnsiFactory` and `FilePlainFactory` classes.
- No per-channel minimum level and no HTML output.
- Channels are looked up by name from a table at each write. Fine for a few hundred lines; cache the color if it ever shows up in a profile.
- Only five channels; the rest of the 35 `cout` / `cerr` sites keep their old plain output.
