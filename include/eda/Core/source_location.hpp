#pragma once

#include <cstdint>

namespace eda {

using FileID = std::uint32_t;
inline constexpr FileID InvalidFileID = 0;

struct SourceLocation {
    FileID file_id = InvalidFileID;
    std::uint32_t offset = 0;

    [[nodiscard]]
    constexpr bool isValid() const noexcept {
        return file_id != InvalidFileID;
    }

    constexpr bool operator==(const SourceLocation&) const noexcept = default;
};

struct SourceRange {
    SourceLocation begin;
    SourceLocation end; // Exclusive byte offset.
};

struct LineColumn {
    std::uint32_t line;
    std::uint32_t column;
};

}
