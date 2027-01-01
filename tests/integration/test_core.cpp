#include "eda/Core/config.hpp"
#include "eda/Core/diagnostics.hpp"
#include "eda/Core/logger.hpp"
#include "eda/Core/source_manager.hpp"
#include "support/temp_directory.hpp"

#include <gtest/gtest.h>
#include <sstream>

TEST(CoreIntegrationTest, ConfiguresLoggingLoadsRtlAndReportsItsOriginalLocation) {
    const astro_test::TempDirectory directory;
    const auto rtl = directory.write("top.v", "module top;\n  wire a\nendmodule\n");
    const auto config_path = directory.write("config.json", R"({
        "design":{"top_module":"top","verilog_files":["top.v"]},
        "logging":{"level":"debug"}
    })");

    const auto config = eda::Config::load(config_path);
    eda::Logger logger(config.logging.level);
    EXPECT_TRUE(logger.isEnabled(eda::LogLevel::Debug));
    EXPECT_FALSE(logger.isEnabled(eda::LogLevel::Trace));

    eda::SourceManager sources;
    ASSERT_EQ(config.design.verilog_files.size(), 1u);
    const auto id = sources.loadFile(config.design.verilog_files.front());
    EXPECT_EQ(sources.getContent(id), "module top;\n  wire a\nendmodule\n");

    eda::DiagnosticEngine diagnostics(sources);
    diagnostics.report(eda::Severity::Error, sources.getLocation(id, 19),
                       "expected semicolon");

    std::ostringstream output;
    diagnostics.print(output);
    EXPECT_TRUE(diagnostics.hasErrors());
    EXPECT_EQ(output.str(), std::filesystem::canonical(rtl).string() +
        ":2:8: error: expected semicolon\n  wire a\n       ^\n");
}
