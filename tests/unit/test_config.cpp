#include "eda/Core/config.hpp"
#include "support/temp_directory.hpp"

#include <gtest/gtest.h>
#include <stdexcept>

class ConfigTest : public testing::Test {
protected:
    astro_test::TempDirectory directory;

    void SetUp() override {
        directory.write("top.v", "module top; endmodule\n");
    }

    eda::Config load(std::string_view json) {
        return eda::Config::load(directory.write("config.json", json));
    }
};

TEST_F(ConfigTest, LoadsExplicitSettingsAndResolvesPaths) {
    const auto config = load(R"({
        "design": {"top_module":"top", "verilog_files":["rtl/../top.v"]},
        "frontend": {"include_dirs":["include"], "defines":{"WIDTH":"8"}},
        "platform": {"pdk":"sky130B", "pdk_root":"pdk", "standard_cell_library":"custom_cells"},
        "timing": {"clock_port":"clk", "clock_period_ns":7.5},
        "logging": {"level":"debug", "file":"run.log"}
    })");

    EXPECT_EQ(config.design.top_module, "top");
    ASSERT_EQ(config.design.verilog_files.size(), 1u);
    EXPECT_EQ(config.design.verilog_files.front(), directory.path() / "top.v");
    ASSERT_EQ(config.frontend.include_dirs.size(), 1u);
    EXPECT_EQ(config.frontend.include_dirs.front(), directory.path() / "include");
    EXPECT_EQ(config.frontend.defines.at("WIDTH"), "8");
    EXPECT_EQ(config.platform.pdk, "sky130B");
    EXPECT_EQ(config.platform.standard_cell_library, "custom_cells");
    EXPECT_EQ(config.platform.pdk_root, directory.path() / "pdk");
    EXPECT_EQ(config.timing.clock_port, "clk");
    EXPECT_DOUBLE_EQ(config.timing.clock_period_ns, 7.5);
    EXPECT_EQ(config.logging.level, eda::LogLevel::Debug);
    EXPECT_EQ(config.logging.file, directory.path() / "run.log");
}

TEST_F(ConfigTest, AppliesDefaultsToOptionalSections) {
    const auto config = load(R"({"design":{"top_module":"top","verilog_files":["top.v"]}})");
    EXPECT_TRUE(config.frontend.include_dirs.empty());
    EXPECT_TRUE(config.frontend.defines.empty());
    EXPECT_EQ(config.platform.pdk, "sky130A");
    EXPECT_EQ(config.platform.standard_cell_library, "sky130_fd_sc_hd");
    EXPECT_TRUE(config.platform.pdk_root.empty());
    EXPECT_TRUE(config.timing.clock_port.empty());
    EXPECT_DOUBLE_EQ(config.timing.clock_period_ns, 10.0);
    EXPECT_EQ(config.logging.level, eda::LogLevel::Info);
    EXPECT_EQ(config.logging.file, directory.path() / "astroeda.log");
}

TEST_F(ConfigTest, RejectsMissingMandatoryFields) {
    EXPECT_THROW(load("{}"), std::exception);
    EXPECT_THROW(load(R"({"design":{"verilog_files":["top.v"]}})"), std::exception);
    EXPECT_THROW(load(R"({"design":{"top_module":"top"}})"), std::exception);
}

TEST_F(ConfigTest, RejectsMalformedJson) {
    EXPECT_THROW(load(R"({"design": )"), std::exception);
}

TEST_F(ConfigTest, RejectsInvalidLogLevel) {
    EXPECT_THROW(load(R"({
        "design":{"top_module":"top","verilog_files":["top.v"]},
        "logging":{"level":"verbose"}
    })"), std::runtime_error);
}

TEST_F(ConfigTest, RejectsMissingRtlFile) {
    EXPECT_THROW(load(R"({"design":{"top_module":"top","verilog_files":["missing.v"]}})"),
                 std::runtime_error);
}

TEST_F(ConfigTest, RejectsEmptyDesignInputs) {
    EXPECT_THROW(load(R"({"design":{"top_module":"","verilog_files":["top.v"]}})"),
                 std::runtime_error);
    EXPECT_THROW(load(R"({"design":{"top_module":"top","verilog_files":[]}})"),
                 std::runtime_error);
}

TEST_F(ConfigTest, RejectsNonPositiveClockPeriod) {
    EXPECT_THROW(load(R"({
        "design":{"top_module":"top","verilog_files":["top.v"]},
        "timing":{"clock_period_ns":0}
    })"), std::runtime_error);
}

TEST_F(ConfigTest, RequiresArraysForPathLists) {
    EXPECT_THROW(load(R"({"design":{"top_module":"top","verilog_files":"top.v"}})"),
                 std::exception);
    EXPECT_THROW(load(R"({
        "design":{"top_module":"top","verilog_files":["top.v"]},
        "frontend":{"include_dirs":{"first":"include"}}
    })"), std::exception);
}
