// Source location of the variables

#include <string>
#include source_manager.hpp
#pragma once

namespace {

using FileID = std::uint32_t;

inline constexpr FileID InvalidFileID = 0;

    struct Sourcelocation {
        
        FileID file_id =InvalidFileID;
        std::uint32_t offset =0;

        [[nodiscard]]

        constexpr bool isValid() const noexcept {
            return file_id != InvalidFileID;
        }

        constexpr bool operator==(
        const SourceLocation&) const noexcept = default;

    



    };

    struct SourceRange {

        Sourcelocation begin;
        Sourcelocation end;
        



    };

    struct LineColumn {
        std::uint32_t line;
        std:: uint32_t column;
    } 
    



}