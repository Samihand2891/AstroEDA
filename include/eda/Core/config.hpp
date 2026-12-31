#pragma once
#include <string>

#include <vector>
#include <unordered_map>
#include <filesystem>

#include "include/eda/Core/logger.hpp"


namespace eda {

struct DesignConfig {
    std::string top_module;
    std::vector<std::filesystem::path> verilog_files;
};

struct FrontendConfig {

    std::vector<std::filesystem::path> include_dirs;
    std::unordered_map<std::string, std::string> defines;

};
struct PlatformConfig {
    std::string pdk = "sky130A";
    std::filesystem::path pdk_root;
    std::string standard_cell_library = "sky130_fd_sc_hd";
};

struct TimingConfig {
    std::string clock_port;
    double clock_period_ns = 10.0;
};

struct LoggingConfig {
    LogLevel level = LogLevel::Info;
    std::filesystem::path file = "astroeda.log";
};

struct Config {

    DesignConfig design;
    FrontendConfig frontend;
    PlatformConfig platform;
    TimingConfig timing;
    LoggingConfig logging;

    [[nodiscard]]
    static Config load(const std::filesystem::path& path);

    void validate() const;
};






}