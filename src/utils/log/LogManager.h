#pragma once
// Purpose : owns the outputs and fans every message out to all of them. Subsystems get a small Logger handle.
// See also: LogFactory.h
// Test    : tests/utils/test_log_LogFormat.cpp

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

    template <class... A>
    void debug(const A&... a) const {
        emit(Level::debug, a...);
    }
    template <class... A>
    void info(const A&... a) const {
        emit(Level::info, a...);
    }
    template <class... A>
    void warn(const A&... a) const {
        emit(Level::warn, a...);
    }
    template <class... A>
    void error(const A&... a) const {
        emit(Level::error, a...);
    }

private:
    template <class... A>
    void emit(Level level, const A&... a) const;
};

class LogManager {
public:
    void add_output(const ILogFactory& factory) {
        m_outputs.push_back({factory.make_formatter(), factory.make_sink()});
    }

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

template <class... A>
void Logger::emit(Level level, const A&... a) const {
    if (mgr == nullptr) return;
    std::ostringstream text;
    (text << ... << a);  // same as the old `std::cout << a << b << c`
    mgr->write(level, channel, text.str());
}

}  // namespace swish::util::log
