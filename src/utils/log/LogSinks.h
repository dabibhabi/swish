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
    virtual ~ILogSink()                                    = default;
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
