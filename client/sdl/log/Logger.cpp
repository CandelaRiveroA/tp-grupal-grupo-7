#include "sdl/log/Logger.h"

#include <iostream>

#include "sdl/context/SdlConstants.h"

namespace sdl {

Logger::Logger():
        prefixes_{
                {LogLevel::Info, kLogInfoPrefix},
                {LogLevel::Warning, kLogWarningPrefix},
                {LogLevel::Error, kLogErrorPrefix},
        } {}

void Logger::info(const std::string& message) const { log(LogLevel::Info, message); }

void Logger::warning(const std::string& message) const { log(LogLevel::Warning, message); }

void Logger::error(const std::string& message) const { log(LogLevel::Error, message); }

void Logger::log(LogLevel level, const std::string& message) const {
    std::clog << prefixes_.at(level) << message << std::endl;
}

}  // namespace sdl
