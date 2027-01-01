#pragma once

#include "eda/Core/source_location.hpp"

#include <string> 
#include <cstdint>
#include <filesystem>
#include <vector>
#include <string_view>
#include <deque>
#include <unordered_map>

namespace eda {


    class SourceManager {

    public: 
        SourceManager() = default;
        SourceManager(const SourceManager&) = delete;
        SourceManager& operator=(const SourceManager&) = delete;


        FileID loadFile(const std::filesystem::path & path);

        FileID addVirtualFile(
            std :: string name,
            std :: string content
        );

        [[nodiscard]]

        std:: string_view getFilename(FileID id) const;

         [[nodiscard]]
        std :: string_view getContent(FileID  id) const;

         [[nodiscard]]
         std :: size_t getFileSize(FileID  id) const;

         [[nodiscard]]
         std:: size_t getFileCount() const noexcept;

         [[nodiscard]]
        SourceLocation getLocation(
        FileID id,
        std::uint32_t offset
        ) const;

        [[nodiscard]]
        bool isValidLocation(SourceLocation loc) const noexcept;

        // Line and column resolution
        [[nodiscard]]
        LineColumn getLineColumn(SourceLocation loc) const;

        [[nodiscard]]
        std::uint32_t getLine(SourceLocation loc) const;

        [[nodiscard]]
        std::uint32_t getColumn(SourceLocation loc) const;

    // Source text extraction
        [[nodiscard]]
        std::string_view getLineText(
        FileID id,
        std::uint32_t line
            ) const;

        [[nodiscard]]
        std::string_view getSourceText(SourceRange range) const;

    // Human-readable location
        [[nodiscard]]
        std::string formatLocation(SourceLocation loc) const;

    private :
            struct SourceFile {
                std::string filename;
                std::string content;
                std::vector<std::uint32_t> line_offsets;


            };

            std::deque<SourceFile> files_;
            std::unordered_map<std::string , FileID> path_to_id_;

            [[nodiscard]]
            const SourceFile& getFile(FileID id) const;

            static std::vector<std::uint32_t>
                buildLineOffsets(std::string_view content);

            FileID registerFile(
                std::string filename,
                std::string content
                );


    };







}