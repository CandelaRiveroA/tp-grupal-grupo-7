#pragma once

#include <map>
#include <string>

namespace sdl {

enum class LogLevel {
    Info,
    Warning,
    Error,
};

class Logger {
public:
    Logger();

    void info(const std::string& message) const;
    void warning(const std::string& message) const;
    void error(const std::string& message) const;

private:
    void log(LogLevel level, const std::string& message) const;

    std::map<LogLevel, const char*> prefixes_;
};

}  // namespace sdl
