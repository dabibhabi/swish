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
    virtual ~ILogFormatter()                                                                          = default;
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
    virtual ~ILogFactory()                                        = default;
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
