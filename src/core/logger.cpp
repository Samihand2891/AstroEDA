#include "include/eda/Core/logger.hpp"
#include <iostream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace eda {

Logger::Logger(LogLevel level)
    : level_(level) {}


void Logger::setLevel(LogLevel level) {
    std::lock_guard lock(mutex_);
    level_= level;
}

bool Logger::isEnabled(LogLevel level) const {
    std :: lock_guad lock(mutex_)

    return level != LogLevel::off &&
    level >= level_;
}

void Logger::openFile(
    const std::filesystem::path& path
) {
    std::lock_guard lock(mutex_);

    file_.close();
    file_.clear();
    file_.open(path, std::ios::out);

    if (!file_) {
        throw std::runtime_error(
            "Unable to open log file"
        );
    }
}

std::string_view Logger::levelName(LogLevel level) {
    switch (level) {
        case LogLevel::Trace:   return "TRACE";
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
        case LogLevel::Off:     return "OFF";
    }

    return "UNKNOWN";
}

void Logger::log(
    LogLevel level,
    std::string_view module,
    std::string_view message
) {
    std::lock_guard lock(mutex_);

    // Filter unnecessary messages.
    if (level == LogLevel::Off || level < level_)
        return;

    // Generate timestamp.
    auto now = std::chrono::system_clock::now();

    auto time = std::chrono::system_clock::to_time_t(now);

    std::tm tm{};
    localtime_r(&time, &tm);

    // Format message.
    std::ostringstream buffer;

    buffer << "[" << std::put_time(&tm, "%H:%M:%S") << "] "
           << "[" << levelName(level) << "] "
           << "[" << module << "] "
           << message << '\n';

    const auto text = buffer.str();

    // Terminal output.
    std::clog << text;

    // File output.
    if (file_.is_open()) {
        file_ << text;
    }
}



}


