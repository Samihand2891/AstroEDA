#include "eda/Core/logger.hpp"
#include "support/temp_directory.hpp"

#include <algorithm>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <regex>
#include <string>
#include <thread>
#include <vector>

using eda::LogLevel;

static std::string readLog(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not read the test log");
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

TEST(LoggerTest, FiltersByMinimumLevel) {
    const astro_test::TempDirectory directory;
    const auto path = directory.path() / "run.log";
    {
        eda::Logger logger(LogLevel::Warning);
        logger.openFile(path);
        EXPECT_FALSE(logger.isEnabled(LogLevel::Info));
        EXPECT_TRUE(logger.isEnabled(LogLevel::Warning));
        EXPECT_TRUE(logger.isEnabled(LogLevel::Error));
        logger.log(LogLevel::Info, "Core", "hidden");
        logger.log(LogLevel::Warning, "Core", "visible");
    }
    const auto log = readLog(path);
    EXPECT_EQ(log.find("hidden"), std::string::npos);
    EXPECT_NE(log.find("[WARN] [Core] visible\n"), std::string::npos);
}

TEST(LoggerTest, WritesTimestampLevelModuleAndMessage) {
    const astro_test::TempDirectory directory;
    const auto path = directory.path() / "run.log";
    {
        eda::Logger logger;
        logger.openFile(path);
        logger.log(LogLevel::Info, "Core", "loaded");
    }
    const std::regex format(R"(\[[0-9]{2}:[0-9]{2}:[0-9]{2}\] \[INFO\] \[Core\] loaded\n)");
    EXPECT_TRUE(std::regex_match(readLog(path), format));
}

TEST(LoggerTest, RejectsInvalidLogPath) {
    const astro_test::TempDirectory directory;
    eda::Logger logger;
    EXPECT_THROW(logger.openFile(directory.path() / "missing" / "run.log"), std::runtime_error);
    EXPECT_NO_THROW(logger.openFile(directory.path() / "valid.log"));
}

TEST(LoggerTest, OffDisablesAllOutput) {
    const astro_test::TempDirectory directory;
    const auto path = directory.path() / "run.log";
    {
        eda::Logger logger(LogLevel::Off);
        logger.openFile(path);
        EXPECT_FALSE(logger.isEnabled(LogLevel::Error));
        logger.log(LogLevel::Error, "Core", "hidden");
        logger.setLevel(LogLevel::Trace);
        EXPECT_FALSE(logger.isEnabled(LogLevel::Off));
        logger.log(LogLevel::Off, "Core", "also hidden");
    }
    EXPECT_TRUE(readLog(path).empty());
}

TEST(LoggerTest, ChangingLevelAppliesToSubsequentMessages) {
    const astro_test::TempDirectory directory;
    const auto path = directory.path() / "run.log";
    {
        eda::Logger logger;
        logger.openFile(path);
        logger.log(LogLevel::Debug, "Core", "before");
        logger.setLevel(LogLevel::Debug);
        EXPECT_TRUE(logger.isEnabled(LogLevel::Debug));
        logger.log(LogLevel::Debug, "Core", "after");
    }
    const auto log = readLog(path);
    EXPECT_EQ(log.find("before"), std::string::npos);
    EXPECT_NE(log.find("[DEBUG] [Core] after\n"), std::string::npos);
}

TEST(LoggerTest, ConcurrentWritesKeepEachRecordIntact) {
    const astro_test::TempDirectory directory;
    const auto path = directory.path() / "run.log";
    constexpr int workers = 4;
    constexpr int messages = 8;
    {
        eda::Logger logger;
        logger.openFile(path);
        std::vector<std::jthread> threads;
        for (int worker = 0; worker < workers; ++worker) {
            threads.emplace_back([&, worker] {
                for (int message = 0; message < messages; ++message) {
                    logger.log(LogLevel::Info, "Worker",
                               std::to_string(worker) + "/" + std::to_string(message));
                }
            });
        }
    }

    std::ifstream log(path);
    ASSERT_TRUE(log.is_open());
    const std::string module = "[INFO] [Worker] ";
    std::vector<std::string> actual;
    for (std::string line; std::getline(log, line);) {
        const auto start = line.find(module);
        ASSERT_EQ(start, 11u) << line;
        actual.push_back(line.substr(start + module.size()));
    }

    std::vector<std::string> expected;
    for (int worker = 0; worker < workers; ++worker) {
        for (int message = 0; message < messages; ++message) {
            expected.push_back(std::to_string(worker) + "/" + std::to_string(message));
        }
    }
    std::sort(actual.begin(), actual.end());
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(actual, expected);
}
