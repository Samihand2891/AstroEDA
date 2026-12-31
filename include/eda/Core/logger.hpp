#include <ostream>
#pragma once

#include <string_view>
#include <fstream>
#include <filesystem>
#include <mutex>


#pragma once

#include <string_view>
#include <fstream>
#include <filesystem>
#include <mutex>

namespace eda {

enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warning,
    Error,
    Off
};

class Logger {
public:
    explicit Logger(LogLevel level = LogLevel::Info);

    void setLevel(LogLevel level);

    void openFile(const std::filesystem::path& path);

    void log(
        LogLevel level,
        std::string_view module,
        std::string_view message
    );

    [[nodiscard]]
    bool isEnabled(LogLevel level) const;

private:
    LogLevel level_;

    std::ofstream file_;

    mutable std::mutex mutex_;

    static std::string_view levelName(LogLevel level);
};

}
