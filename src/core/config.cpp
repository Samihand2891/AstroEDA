#include "eda/Core/config.hpp"

#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>
#include <cmath>

namespace eda {

using json = nlohmann::json;

namespace fs = std::filesystem;

static LogLevel parseLogLevel(const std::string& level) {
    if (level == "trace")   return LogLevel::Trace;
    if (level == "debug")   return LogLevel::Debug;
    if (level == "info")    return LogLevel::Info;
    if (level == "warning") return LogLevel::Warning;
    if (level == "error")   return LogLevel::Error;
    if (level == "off")     return LogLevel::Off;

    throw std::runtime_error("Invalid log level: " + level);
}

Config Config::load(const fs::path& path) {
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error(
            "Cannot open configuration: " + path.string()
        );
    }

    json j;
    file >> j;

    Config cfg;

    // Resolve relative paths against config directory.
    auto base = fs::absolute(path).parent_path();

    auto resolve = [&base](const fs::path& p) {
        return (base / p).lexically_normal();
    };

    // Design configuration.
    const auto& design = j.at("design");

    cfg.design.top_module =
        design.at("top_module").get<std::string>();

    const auto& verilog_files = design.at("verilog_files");
    if (!verilog_files.is_array()) {
        throw std::runtime_error("design.verilog_files must be an array");
    }
    for (const auto& rtl : verilog_files) {
        cfg.design.verilog_files.push_back(
            resolve(rtl.get<std::string>())
        );
    }

    // Frontend configuration.
    auto frontend = j.value("frontend", json::object());

    const auto include_dirs = frontend.value("include_dirs", json::array());
    if (!include_dirs.is_array()) {
        throw std::runtime_error("frontend.include_dirs must be an array");
    }
    for (const auto& dir : include_dirs) {

        cfg.frontend.include_dirs.push_back(
            resolve(dir.get<std::string>())
        );
    }

    cfg.frontend.defines = frontend.value(
        "defines",
        std::unordered_map<std::string, std::string>{}
    );

    // Platform configuration.
    auto platform = j.value("platform", json::object());

    cfg.platform.pdk =
        platform.value("pdk", "sky130A");

    if (platform.contains("pdk_root")) {
        cfg.platform.pdk_root = resolve(
            platform.at("pdk_root").get<std::string>()
        );
    }

    cfg.platform.standard_cell_library =
        platform.value(
            "standard_cell_library",
            "sky130_fd_sc_hd"
        );

    // Timing configuration.
    auto timing = j.value("timing", json::object());

    cfg.timing.clock_port =
        timing.value("clock_port", "");

    cfg.timing.clock_period_ns =
        timing.value("clock_period_ns", 10.0);

    // Logging configuration.
    auto logging = j.value("logging", json::object());

    cfg.logging.level = parseLogLevel(
        logging.value("level", "info")
    );

    cfg.logging.file = resolve(
        logging.value("file", "astroeda.log")
    );

    cfg.validate();

    return cfg;
}

void Config::validate() const {
    if (design.top_module.empty()) {
        throw std::runtime_error("Top module is empty");
    }

    if (design.verilog_files.empty()) {
        throw std::runtime_error("No Verilog files specified");
    }

    for (const auto& file : design.verilog_files) {
        if (!fs::is_regular_file(file)) {
            throw std::runtime_error(
                "Verilog file not found: " + file.string()
            );
        }
    }

    if (!std::isfinite(timing.clock_period_ns) ||
        timing.clock_period_ns <= 0.0) {
        throw std::runtime_error("Invalid clock period");
    }
}

}
