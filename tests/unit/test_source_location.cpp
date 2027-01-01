#include "eda/Core/source_location.hpp"

#include <gtest/gtest.h>

TEST(SourceLocationTest, DefaultLocationIsInvalid) {
    const eda::SourceLocation location;
    EXPECT_FALSE(location.isValid());
    EXPECT_EQ(location.file_id, eda::InvalidFileID);
    EXPECT_EQ(location.offset, 0u);
}

TEST(SourceLocationTest, StoresFileAndOffset) {
    const eda::SourceLocation location{2, 42};
    EXPECT_TRUE(location.isValid());
    EXPECT_EQ(location.file_id, 2u);
    EXPECT_EQ(location.offset, 42u);
}

TEST(SourceLocationTest, EqualityChecksFileAndOffset) {
    const eda::SourceLocation location{2, 42};
    EXPECT_EQ(location, (eda::SourceLocation{2, 42}));
    EXPECT_NE(location, (eda::SourceLocation{3, 42}));
    EXPECT_NE(location, (eda::SourceLocation{2, 43}));
}
