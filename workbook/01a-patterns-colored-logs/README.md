# 01a. Colored logs (abstract factory + log manager)

> **Kind:** 🧩 patterns · **Effort:** 1-2 days (estimate) · **Needs:** nothing; a subtask of [01 GPU baseline](../01-gpu-baseline/README.md), best done before its measuring steps (task 21 shows the same factory style on passes) · **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-27. The solution was not compiled or run.*

> [!tip] Rushed path
> This task is an exercise, so follow **[GUIDE.md](GUIDE.md)**: it tells you which colors, which log lines and exactly where
> to put them, with a checkbox and a test after every step. Keep your notes in [notes/](notes/notes.md). The rest of
> this page is the background and the full-size plan.

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** run `grep -rn "std::cout\|std::cerr" src | wc -l` and list the `[tag]` names it prints. Each distinct tag is a channel.
> - [ ] **Measure:** run `make debug` once and screenshot the terminal. Count how many lines you can tell apart at a glance (probably none).
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a pure function that turns (level, channel, message) into one string, with a test, then the sinks, the factory and the manager.
> - [ ] **Done-check:** the terminal shows camera, GPU and corridor lines in different colors, and `swish.log` holds the same lines with the same colors (`less -R swish.log`).
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Right now every part of the app prints text in the same plain color, so a camera message, a GPU message and a
corridor message look alike. Terminals can color text if you wrap it in small invisible codes. This task builds
a **log manager**: one place every message goes through. It tags each message with a **channel** (camera, GPU,
corridor...) and a **level** (info, warning, error), colors it, and sends it to the screen and to a file at the
same time. Think of a newsroom desk: reporters hand every story to one editor, who decides which stamp goes on it
and which papers (screen, file) get a copy.

## Why it matters

When you run the profiler task or any rain task you need to find "which line came from the GPU?" while the
terminal scrolls past. A color per channel makes that instant. A log file with the same text lets you compare two
runs (rain 0 vs rain 1.0) after the app has closed. It also gives you a clean place to turn one noisy channel
down without touching code.

## What exists today

Nothing central. There is no logger class. Output is raw `std::cout` / `std::cerr` with a hand-typed `[tag]`.

| Where | What is there now |
|---|---|
| `src/**` (35 sites) | `std::cout << "[corridor] ..."` (6), `std::cerr << "[GpuProfiler] ..."` (2), `[FrameCapture]`, `[CarConfig]`, `[wiper]`, `[weather]`, `[ssaa]`, `[sky]`, `[lab]`, `[IBL]`, `[Device]`, `[camera]`, `[Renderer]` |
| `src/renderer/GpuProfiler/GpuProfiler.cpp:50-60` | The startup line you wrote down in task 01 is a `std::cerr` line |
| `src/main.cpp` | Wraps startup in a try for asset or config errors; a good place to print an error in red |
| [docs/DESIGN_PATTERNS.md §3.3 and §3.3.1](../../docs/DESIGN_PATTERNS.md) | §3.3 says "no abstract factory" for swapchain policy. §3.3.1 records the exception for logs: a family of log kinds |
| [src/utils/README.md](../../src/utils/README.md) | How to add a new utils helper (follow it) |
| `src/renderer/Passes/PassRegistry.*` | The existing factory-and-registry style in this repo; match its naming |

Two rules from `CLAUDE.md` shape the design: `utils/` may depend only on std (and GLM / Vulkan headers), and there
must be **no parallel global singletons**. So the manager is owned by `App` and handed out, not a global.

## Measure first

- Run `make debug` and copy the first 30 log lines into your notes.
- Count the tags: `grep -rhoE '\[[A-Za-z]+\]' src | sort | uniq -c | sort -rn`.
- Prediction to write down: how many distinct channels do you expect, and which three will be the noisiest?

## Your task

1. Define the vocabulary: **level** (debug, info, warn, error), **channel** (a name plus a color), **style** (plain, ANSI, HTML).
2. Write one pure function that formats a line for a given style. No I/O. Unit-test it.
3. Define two small interfaces: a **formatter** (string in, string out) and a **sink** (writes a string somewhere).
4. Define an **abstract factory** that makes a matching formatter and sink pair, and at least three concrete factories:
   console with colors, file with the same colors, file plain.
5. Write a **LogManager** that owns the pairs, knows each channel's minimum level, and fans every message out to all of them.
6. Own the manager in `App`. Give subsystems a tiny channel handle (`Logger`) instead of a global.
7. Move three channels over first (GPU, camera, corridor). Leave the other prints alone until the first three feel right.
8. Honour `NO_COLOR` and stop coloring when the output is not a terminal.

Optional: an HTML file factory (colors in a browser), a `--log-level` or env var, a per-run file name with a timestamp.

## Done when

- [ ] `make debug` shows the GPU, camera and corridor lines in three different colors, and errors in red
- [ ] `swish.log` (path of your choice, inside the user cache dir) has the same lines; `less -R swish.log` shows the same colors
- [ ] `NO_COLOR=1 make debug` prints plain text, and `make debug 2>&1 | cat` prints plain text (not a terminal)
- [ ] A `[log]` unit test checks the exact string for each style, including an empty message and a message with `[` in it
- [ ] The release build (`make build`) compiles and a run still prints its startup lines
- [ ] `make test` and `make test-debug` pass, `make check` is clean, and a CHANGELOG entry exists (this changes console output on purpose)

## Think about it first

1. A color is just text. What exactly do you write to a terminal to turn red on, and what must you write after the message? What happens if you forget the second part?
2. A `.txt` file has no color. What does it mean for a file to hold "the same colors"? Which viewers show it (`cat`, `less -R`, a browser)?
3. Why must the formatter and the sink be chosen **together**? Give one pairing that would be wrong.
4. Why is a global `log()` function convenient but against this repo's rules? What do you hand out instead?
5. If two threads log at once, what can go wrong with one line? Where would you put the lock?
6. A program crashes right after logging. Is the last line in the file? What decides that?

> [!question] Interview nugget: Bloomberg, Stripe
> "Your service logs 50,000 lines a second. Where does the cost of a log call go, and how do you make a disabled debug line almost free?" You can answer only if you decided where the level check sits and what you did about building the message string before the check.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The 35 print sites: `grep -rn "std::cout\|std::cerr" src`.
> - The factory style to copy: `src/renderer/Passes/PassRegistry.h` and `PassList.def`, and [task 21](../21-patterns-pass-factory-and-strategy/README.md).
> - The rule about families of products: [docs/DESIGN_PATTERNS.md §3.3](../../docs/DESIGN_PATTERNS.md).
> - Where new helpers go and how they are named: [src/utils/README.md](../../src/utils/README.md) and `make new-class NAME=LogManager DIR=utils/log`.
> - Where the user cache dir comes from: `util::paths::user_cache_dir()` in `src/utils/io/AppPaths.h`.
> - Terminal color codes: search for "ANSI escape code SGR" and the `NO_COLOR` convention (no-color.org).

> [!hint]- Hint 2: the approach
>
> Work in this order. Each step compiles and tests on its own.
>
> 1. **Pure core first.** `format_line(Style, Level, channel, message)`. A color is the text `ESC [ <number> m` before and `ESC [ 0 m` after. Write the test before the function.
> 2. **Sinks.** One that writes to `stderr`, one that appends to a file. Flush the file on warn and error so a crash does not lose them.
> 3. **Formatters.** Three tiny classes that call the pure function with a fixed style.
> 4. **The abstract factory.** One interface that makes a (formatter, sink) pair. Each concrete factory picks the matching pair. This is the only place that knows which style goes with which destination.
> 5. **The manager.** It takes factories, builds the pairs, keeps a minimum level per channel, locks once per message and writes to every pair.
> 6. **Wire it.** `App` owns the manager. Hand out `Logger` handles. Convert GPU, camera and corridor.
> 7. **Look at it.** Run it, screenshot the terminal, open the file with `less -R`.

> [!hint]- Hint 3: a snippet for the hard part
>
> The pure formatter and the factory interface. Everything else is plumbing around these two.
>
> ```cpp
> // src/utils/log/LogFormat.h  (std only, no I/O, unit-testable)
> namespace swish::util::log {
> enum class Level : u8 { debug, info, warn, error };
> enum class Style : u8 { plain, ansi };
>
> // Color code per channel; 0 means "use the level color only".
> constexpr const char* level_color(Level l) {
>     switch (l) {
>         case Level::error: return "31";  // red
>         case Level::warn:  return "33";  // yellow
>         case Level::debug: return "90";  // grey
>         default:           return "";    // info: the channel color decides
>     }
> }
>
> inline std::string format_line(Style s, Level l, std::string_view channel, std::string_view channelColor,
>                                std::string_view msg) {
>     std::string line = "[" + std::string(channel) + "] " + std::string(msg);
>     if (s == Style::plain) return line;
>     const std::string_view color = *level_color(l) ? level_color(l) : channelColor;
>     return "\x1b[" + std::string(color) + "m" + line + "\x1b[0m";
> }
> }  // namespace swish::util::log
> ```
>
> ```cpp
> // The family: a formatter and a sink that must match.
> class ILogFactory {
> public:
>     virtual ~ILogFactory() = default;
>     virtual std::unique_ptr<ILogFormatter> make_formatter() const = 0;
>     virtual std::unique_ptr<ILogSink>      make_sink() const      = 0;
> };
> ```

> [!question] Interview nugget: Two Sigma, Jane Street
> "Why is `LogManager` not a singleton, and what do you pay for that?" Pasting the solution gives you the answer without the cost: every subsystem must be handed a handle, and you will feel it.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code, not compiled and never run. Names of new files and classes are mine.
>
> **Layout** (sources are globbed, so no CMake edit; `make new-class` scaffolds each pair):
>
> | File | Holds |
> |---|---|
> | `src/utils/log/LogFormat.h` | `Level`, `Style`, `format_line` (pure). Hint 3 |
> | `src/utils/log/LogChannel.h` | the channel table: name, color code |
> | `src/utils/log/LogSink/LogSink.{h,cpp}` | `ILogSink`, `ConsoleSink`, `FileSink` |
> | `src/utils/log/LogFactory/LogFactory.{h,cpp}` | `ILogFactory` and the concrete factories |
> | `src/utils/log/LogManager/LogManager.{h,cpp}` | `LogManager`, `Logger` |
> | `tests/utils/test_log_LogFormat.cpp` | tag `[log]` |
>
> **1. Channels** (one table, the single source of truth for colors):
>
> | Channel | Color | Code | Used for |
> |---|---|---|---|
> | `GPU` | magenta | 35 | GpuProfiler, FrameCapture, Device |
> | `camera` | cyan | 36 | camera cycling |
> | `corridor` | green | 32 | road and corridor build |
> | `render` | blue | 34 | Renderer, IBL, ssaa, sky |
> | `weather` | bright blue | 94 | weather, wiper |
> | `config` | white | 37 | CarConfig, config load |
>
> Levels override the channel color: warn is yellow, error is red, debug is grey. So an error from any channel is red.
>z
> **2. Sinks:**
>
> ```cpp
> class ILogSink {
> public:
>     virtual ~ILogSink() = default;
>     virtual void write(std::string_view line, Level level) = 0;  // line has no trailing newline
> };
>
> class ConsoleSink final : public ILogSink {
> public:
>     void write(std::string_view line, Level) override { std::cerr << line << '\n'; }
> };
>
> class FileSink final : public ILogSink {
> public:
>     explicit FileSink(const std::filesystem::path& p) : m_out(p, std::ios::app) {}
>     void write(std::string_view line, Level l) override {
>         m_out << line << '\n';
>         if (l >= Level::warn) m_out.flush();  // keep errors if the app crashes
>     }
> private:
>     std::ofstream m_out;
> };
> ```
>
> Reason: everything goes to `stderr` so screen and file keep one order. The file flushes on warn and above, not on every line.
>
> **3. Formatters and factories:**
>
> ```cpp
> class ILogFormatter {
> public:
>     virtual ~ILogFormatter() = default;
>     virtual std::string format(Level, std::string_view channel, std::string_view msg) const = 0;
> };
> // AnsiFormatter / PlainFormatter: each holds a Style and calls format_line.
>
> class ConsoleFactory final : public ILogFactory {
> public:
>     std::unique_ptr<ILogFormatter> make_formatter() const override {
>         const bool color = isatty(STDERR_FILENO) && !std::getenv("NO_COLOR");
>         return color ? std::make_unique<AnsiFormatter>() : std::make_unique<PlainFormatter>();
>     }
>     std::unique_ptr<ILogSink> make_sink() const override { return std::make_unique<ConsoleSink>(); }
> };
>
> class FileAnsiFactory final : public ILogFactory {  // same colors as the screen; view with `less -R`
>     explicit FileAnsiFactory(std::filesystem::path p) : m_path(std::move(p)) {}
>     // make_formatter -> AnsiFormatter, make_sink -> FileSink(m_path)
> };
> class FilePlainFactory final : public ILogFactory { /* PlainFormatter + FileSink */ };
> ```
>
> Reason: the decision "color or not" lives in the factory that knows the destination. A `FileSink` never has to ask whether it is a terminal.
>
> **4. Manager and handle:**
>
> ```cpp
> class LogManager {
> public:
>     void add_output(const ILogFactory& f) { m_outputs.push_back({f.make_formatter(), f.make_sink()}); }
>     void set_level(std::string_view channel, Level min) { m_min[std::string(channel)] = min; }
>
>     void write(Level l, std::string_view channel, std::string_view msg) {
>         if (l < min_level(channel)) return;           // cheap check first
>         const std::lock_guard lock(m_mutex);          // one lock per message, so lines never interleave
>         for (auto& o : m_outputs) o.sink->write(o.fmt->format(l, channel, msg), l);
>     }
>     Logger channel(std::string_view name) { return Logger{this, name}; }
> private:
>     struct Output { std::unique_ptr<ILogFormatter> fmt; std::unique_ptr<ILogSink> sink; };
>     std::vector<Output>                      m_outputs;
>     std::unordered_map<std::string, Level>   m_min;
>     std::mutex                               m_mutex;
> };
>
> struct Logger {  // a sub-component, so a struct (owner rule in CLAUDE.md)
>     LogManager*      mgr;
>     std::string_view channel;
>     void info(std::string_view m) const  { mgr->write(Level::info, channel, m); }
>     void warn(std::string_view m) const  { mgr->write(Level::warn, channel, m); }
>     void error(std::string_view m) const { mgr->write(Level::error, channel, m); }
> };
> ```
>
> `channel` is a `string_view`, so pass string literals only (their storage lives for the whole program).
>
> **5. Wiring:** in `App`, after the paths are known:
> `m_log.add_output(ConsoleFactory{}); m_log.add_output(FileAnsiFactory{cache_dir / "swish.log"});`
> then pass `m_log.channel("GPU")` into `GpuProfiler::init` and so on. Replace the 2 GPU prints first.
>
> **6. Tests** in `tests/utils/test_log_LogFormat.cpp`:
>
> ```cpp
> TEST_CASE("format_line: plain has no escape codes", "[log]") {
>     REQUIRE(log::format_line(log::Style::plain, log::Level::info, "GPU", "35", "hi") == "[GPU] hi");
> }
> TEST_CASE("format_line: ansi wraps and resets", "[log]") {
>     REQUIRE(log::format_line(log::Style::ansi, log::Level::info, "GPU", "35", "hi") == "\x1b[35m[GPU] hi\x1b[0m");
>     REQUIRE(log::format_line(log::Style::ansi, log::Level::error, "GPU", "35", "x") == "\x1b[31m[GPU] x\x1b[0m");
> }
> TEST_CASE("format_line: empty message and brackets survive", "[log]") {
>     REQUIRE(log::format_line(log::Style::plain, log::Level::info, "a", "", "") == "[a] ");
>     REQUIRE(log::format_line(log::Style::plain, log::Level::info, "a", "", "[x]") == "[a] [x]");
> }
> ```
>
> **7. Files:** a `.txt` cannot hold color by itself. The nearest thing is to write the same escape codes into the
> file (`FileAnsiFactory`). `cat` shows them as junk, `less -R` and `bat` show real colors. For a viewer anyone can
> open, add a fourth factory that writes HTML (`<span style="color:...">`); that is the optional stretch.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Keep `std::cout` and add colors by hand at each site | Zero new code | 35 places to edit; no file output; colors drift | Never for more than a few lines |
| A small `log(channel, msg)` free function with a global | 20 lines, easy to call | A global, against the repo rules; hard to test; cannot swap the sink | A throwaway script |
| One `Logger` class with a color switch and a file flag (no factory) | Simplest thing that works | Every new destination edits the same class and its `if` chain | Two destinations, no more |
| **Abstract factory + manager (the Solution)** | A new destination is a new factory class; core stays pure and tested | More files than the problem strictly needs | When you want to practise the pattern, or expect HTML, JSON or network sinks |
| spdlog (a library) | Colors, files, rotation, async, all done | A new dependency; `vendor/` rules; you learn less | A real project that must ship soon |

The Solution uses the fourth row. Be honest with yourself: for colors on screen and a file, the third row is enough.
This task exists so you build the pattern once on a problem small enough to finish in a day or two.

## Pattern in play

**Abstract factory.** An interface that creates a *family* of related objects, so the caller never names the
concrete classes. Here the family is (formatter, sink): they must match, because a file you want to read with
`cat` needs a plain formatter and a file you view with `less -R` needs an ANSI one. The concrete factory is the one
place that decides the pairing.

This is different from [DESIGN_PATTERNS.md §3.3](../../docs/DESIGN_PATTERNS.md), which rejected an abstract factory
for swapchain policy because that was two data tables, not several interchangeable objects. Here there are two
interchangeable objects per destination, and a third kind (HTML) would add more. It is still a thin family; that
is why the trade-offs table lists a simpler option. The decision to use it anyway, because we will log many kinds
of things and want each line labelled by kind, is recorded in [§3.3.1](../../docs/DESIGN_PATTERNS.md). When you
finish, correct §3.3.1 with what you learned (for example, whether a kind ever needed its own class).

The **log manager** is a registry plus fan-out, like `PassRegistry` and its observer. The `Logger` handle is a
small struct (owner rule: a sub-component is a `struct`). The pure `format_line` is the same split as
`TimestampMath.h` in task 01: logic with no I/O, so a test needs no terminal.

## Pitfalls

- Forgetting the reset code `ESC [ 0 m`. The whole rest of the terminal turns red.
- Writing color codes when output is piped (`| grep`, a CI log). Check `isatty` and `NO_COLOR`.
- Sending screen output to `stdout` and the file to `stderr` (or the reverse). Lines then arrive out of order. Use one stream.
- Building an expensive message string and then discarding it because the level is off. Check the level first, or take a lambda.
- A global manager. It works, and then tests and the second window of the app share state. Hand out handles.
- Not flushing the file. After a crash, the last and most useful lines are missing.
- A `string_view` channel name that points at a temporary string. Use literals, or store a `std::string`.
- `std::format` is not available on every toolchain yet (AppleClang depends on the macOS SDK). Build strings with `std::string` and `std::to_string` unless both compilers accept it.
- Matching `grep` patterns that start with `[` after colors are added: the line now starts with an escape code. Use `grep -a "GPU"` or the plain file.
- Converting all 35 prints in one go. Do three channels, look, then continue.

> [!question] Interview nugget: Stripe, Citadel
> "A log line is slow. Walk me through where the time goes between `log.info(...)` and the bytes reaching disk, and which of those steps you can move off the hot path." Your own flush-on-warn decision from step 2 is the start of the answer.

## Resources

- **Fundamentals (read before any summary):** [FUNDAMENTALS.md](../FUNDAMENTALS.md) for the pattern vocabulary, [no-color.org](https://no-color.org/), and the "ANSI escape code" article (SGR colors section).
- [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) §3 (creational patterns) and §7 (rules for the codebase)
- [src/utils/README.md](../../src/utils/README.md), [docs/CODING_RULES.md](../../docs/CODING_RULES.md)
- [task 21: pass factory and strategy](../21-patterns-pass-factory-and-strategy/README.md), [task 01: GPU baseline](../01-gpu-baseline/README.md) (same pure-core split)
- `isatty(3)` man page, and `std::ofstream` on cppreference
- Secondary: the spdlog README, only to see what a finished logger offers (name only; read it after you build yours)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)
