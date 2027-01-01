
#include <gtest/gtest.h>
#include <stdexcept>

#include "eda/Core/source_manager.hpp"
#include "support/temp_directory.hpp"

TEST(SourceManagerTest, RegisterFile) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "wire a;"
    );

    EXPECT_EQ(id, 1u);
    EXPECT_EQ(sm.getFileCount(), 1u);
    EXPECT_EQ(sm.getFilename(id), "test.v");
    EXPECT_EQ(sm.getContent(id), "wire a;");
    EXPECT_EQ(sm.getFileSize(id), 7u);
}

TEST(SourceManagerTest, ResolveLineColumn) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v",
        "wire a;\nwire b;\nassign a = b;"
    );

    auto loc = sm.getLocation(id, 25);
    auto position = sm.getLineColumn(loc);

    EXPECT_EQ(position.line, 3u);
    EXPECT_EQ(position.column, 10u);
}

TEST(SourceManagerTest, ExtractLine) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "wire a;\nwire b;\n"
    );

    EXPECT_EQ(sm.getLineText(id, 1), "wire a;");
    EXPECT_EQ(sm.getLineText(id, 2), "wire b;");
    EXPECT_EQ(sm.getLineText(id, 3), "");
}

TEST(SourceManagerTest, ExtractSourceRange) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "wire a;"
    );

    eda::SourceRange range{
        sm.getLocation(id, 0),
        sm.getLocation(id, 4)
    };

    EXPECT_EQ(sm.getSourceText(range), "wire");
}

TEST(SourceManagerTest, InvalidFileID) {
    eda::SourceManager sm;

    EXPECT_THROW(
        (void)sm.getContent(0),
        std::out_of_range
    );
}

TEST(SourceManagerTest, InvalidOffset) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "abc"
    );

    EXPECT_THROW(
        (void)sm.getLocation(id, 4),
        std::out_of_range
    );
}

TEST(SourceManagerTest, EndOfFile) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "abc"
    );

    auto loc = sm.getLocation(id, 3);

    EXPECT_TRUE(sm.isValidLocation(loc));
    EXPECT_EQ(sm.getLine(loc), 1u);
    EXPECT_EQ(sm.getColumn(loc), 4u);
}

TEST(SourceManagerTest, EmptyFile) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile("empty.v", "");

    auto loc = sm.getLocation(id, 0);

    EXPECT_EQ(sm.getLine(loc), 1u);
    EXPECT_EQ(sm.getColumn(loc), 1u);
}

TEST(SourceManagerTest, CRLFLineEndings) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "abc\r\ndef\r\n"
    );

    EXPECT_EQ(sm.getLineText(id, 1), "abc");
    EXPECT_EQ(sm.getLineText(id, 2), "def");
    EXPECT_EQ(sm.getLine(sm.getLocation(id, 5)), 2u);
}

TEST(SourceManagerTest, StableContentView) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile("first.v", "wire a;");
    auto view = sm.getContent(id);

    for (int i = 0; i < 1000; ++i) {
        sm.addVirtualFile("other.v", "wire b;");
    }

    EXPECT_EQ(view, "wire a;");
}

TEST(SourceManagerTest, LoadsDiskFileAndPreservesBytes) {
    const astro_test::TempDirectory directory;
    const auto path = directory.write("top.v", "module top;\r\nendmodule\r\n");
    eda::SourceManager sources;

    const auto id = sources.loadFile(path);
    EXPECT_EQ(sources.getFilename(id), std::filesystem::canonical(path).string());
    EXPECT_EQ(sources.getContent(id), "module top;\r\nendmodule\r\n");
    EXPECT_EQ(sources.getLineText(id, 2), "endmodule");
}

TEST(SourceManagerTest, ReusesFileIdForEquivalentPaths) {
    const astro_test::TempDirectory directory;
    const auto path = directory.write("top.v", "module top; endmodule\n");
    eda::SourceManager sources;

    const auto id = sources.loadFile(path);
    EXPECT_EQ(sources.loadFile(directory.path() / "." / "top.v"), id);
    EXPECT_EQ(sources.getFileCount(), 1u);
}

TEST(SourceManagerTest, RejectsMissingFileWithoutRegisteringIt) {
    const astro_test::TempDirectory directory;
    eda::SourceManager sources;

    EXPECT_THROW(sources.loadFile(directory.path() / "missing.v"),
                 std::filesystem::filesystem_error);
    EXPECT_EQ(sources.getFileCount(), 0u);
}

TEST(SourceManagerTest, RejectsReversedCrossFileAndInvalidRanges) {
    eda::SourceManager sources;
    const auto first = sources.addVirtualFile("first.v", "abc");
    const auto second = sources.addVirtualFile("second.v", "xyz");

    EXPECT_THROW((void)sources.getSourceText({{first, 2}, {first, 1}}),
                 std::invalid_argument);
    EXPECT_THROW((void)sources.getSourceText({{first, 0}, {second, 1}}),
                 std::invalid_argument);
    EXPECT_THROW((void)sources.getSourceText({{first, 0}, {first, 4}}),
                 std::out_of_range);
}
