#include "eda/Core/config.hpp"
#include "eda/Core/diagnostics.hpp"
#include "eda/Core/logger.hpp"
#include "eda/Core/source_manager.hpp"

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: astroeda <config.json>\n";
        return 1;
    }

    try {
        const auto config = eda::Config::load(argv[1]);
        eda::Logger logger(config.logging.level);
        if (config.logging.level != eda::LogLevel::Off) {
            logger.openFile(config.logging.file);
        }

        eda::SourceManager sources;
        eda::DiagnosticEngine diagnostics(sources);
        logger.log(eda::LogLevel::Info, "Core", "Configuration loaded");

        for (const auto& path : config.design.verilog_files) {
            try {
                const auto id = sources.loadFile(path);
                logger.log(eda::LogLevel::Info, "Frontend", sources.getFilename(id));
            } catch (const std::exception& error) {
                diagnostics.report(eda::Severity::Error, {}, error.what());
            }
        }

        diagnostics.print(std::cerr);
        return diagnostics.hasErrors() ? 1 : 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
