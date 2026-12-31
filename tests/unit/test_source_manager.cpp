
#include <gtest/gtest.h>
#include <stdexcept>

#include "eda/core/source_manager.hpp"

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
        sm.getContent(0),
        std::out_of_range
    );
}

TEST(SourceManagerTest, InvalidOffset) {
    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "test.v", "abc"
    );

    EXPECT_THROW(
        sm.getLocation(id, 4),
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
