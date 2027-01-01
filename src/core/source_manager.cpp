
#include "eda/Core/source_manager.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>

namespace eda {

// ============================================================
// File management
// ============================================================

FileID SourceManager::loadFile(
    const std::filesystem::path& path
) {
    const auto canonical_path =
        std::filesystem::canonical(path);

    const std::string key = canonical_path.string();

    // Return existing ID if already loaded.
    if (auto it = path_to_id_.find(key);
        it != path_to_id_.end()) {
        return it->second;
    }

    // Open in binary mode to preserve byte offsets.
    std::ifstream file(
        canonical_path,
        std::ios::binary | std::ios::ate
    );

    if (!file) {
        throw std::runtime_error(
            "Unable to open source file: " + key
        );
    }

    const auto size = file.tellg();

    if (size < 0) {
        throw std::runtime_error(
            "Unable to determine file size: " + key
        );
    }

    if (static_cast<std::uint64_t>(size) >=
        std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error(
            "Source file exceeds supported size: " + key
        );
    }

    std::string content(
        static_cast<std::size_t>(size), '\0'
    );

    file.seekg(0, std::ios::beg);

    if (!content.empty() &&
        !file.read(
            content.data(),
            static_cast<std::streamsize>(content.size())
        )) {
        throw std::runtime_error(
            "Unable to read source file: " + key
        );
    }

    const FileID id =
        registerFile(key, std::move(content));

    path_to_id_.emplace(key, id);

    return id;
}


FileID SourceManager::addVirtualFile(
    std::string name,
    std::string content
) {
    return registerFile(
        std::move(name),
        std::move(content)
    );
}


FileID SourceManager::registerFile(
    std::string filename,
    std::string content
) {
    if (content.size() >=
        std::numeric_limits<std::uint32_t>::max()) {
        throw std::length_error(
            "Source file exceeds supported size"
        );
    }

    if (files_.size() >=
        std::numeric_limits<FileID>::max()) {
        throw std::overflow_error(
            "SourceManager file ID capacity exceeded"
        );
    }

    auto line_offsets = buildLineOffsets(content);

    files_.push_back(SourceFile{
        std::move(filename),
        std::move(content),
        std::move(line_offsets)
    });

    // File IDs start at 1.
    return static_cast<FileID>(files_.size());
}


// ============================================================
// Internal file lookup
// ============================================================

const SourceManager::SourceFile&
SourceManager::getFile(FileID id) const {
    if (id == InvalidFileID || id > files_.size()) {
        throw std::out_of_range("Invalid source file ID");
    }

    return files_[id - 1];
}


// ============================================================
// File information
// ============================================================

std::string_view SourceManager::getFilename(
    FileID id
) const {
    return getFile(id).filename;
}


std::string_view SourceManager::getContent(
    FileID id
) const {
    return getFile(id).content;
}


std::size_t SourceManager::getFileSize(
    FileID id
) const {
    return getFile(id).content.size();
}


std::size_t SourceManager::getFileCount()
    const noexcept {
    return files_.size();
}


// ============================================================
// Source location management
// ============================================================

SourceLocation SourceManager::getLocation(
    FileID id,
    std::uint32_t offset
) const {
    SourceLocation loc{id, offset};

    if (!isValidLocation(loc)) {
        throw std::out_of_range(
            "Invalid source location"
        );
    }

    return loc;
}


bool SourceManager::isValidLocation(
    SourceLocation loc
) const noexcept {
    if (loc.file_id == InvalidFileID ||
        loc.file_id > files_.size()) {
        return false;
    }

    const auto& file = files_[loc.file_id - 1];

    // Allow an offset at EOF.
    return loc.offset <= file.content.size();
}


// ============================================================
// Line offset table
// ============================================================

std::vector<std::uint32_t>
SourceManager::buildLineOffsets(
    std::string_view content
) {
    std::vector<std::uint32_t> offsets;

    // The first line begins at byte offset zero.
    offsets.push_back(0);

    for (std::size_t i = 0; i < content.size(); ++i) {
        if (content[i] == '\n') {
            offsets.push_back(
                static_cast<std::uint32_t>(i + 1)
            );
        }
    }

    return offsets;
}


// ============================================================
// Line and column resolution
// ============================================================

LineColumn SourceManager::getLineColumn(
    SourceLocation loc
) const {
    if (!isValidLocation(loc)) {
        throw std::out_of_range(
            "Invalid source location"
        );
    }

    const auto& offsets =
        getFile(loc.file_id).line_offsets;

    // Find the first line start greater than the offset.
    auto it = std::upper_bound(
        offsets.begin(),
        offsets.end(),
        loc.offset
    );

    const auto line_index =
        static_cast<std::size_t>(
            std::distance(offsets.begin(), it) - 1
        );

    const auto line_start = offsets[line_index];

    return LineColumn{
        static_cast<std::uint32_t>(line_index + 1),
        loc.offset - line_start + 1
    };
}


std::uint32_t SourceManager::getLine(
    SourceLocation loc
) const {
    return getLineColumn(loc).line;
}


std::uint32_t SourceManager::getColumn(
    SourceLocation loc
) const {
    return getLineColumn(loc).column;
}


// ============================================================
// Source text extraction
// ============================================================

std::string_view SourceManager::getLineText(
    FileID id,
    std::uint32_t line
) const {
    const auto& file = getFile(id);

    if (line == 0 ||
        line > file.line_offsets.size()) {
        throw std::out_of_range(
            "Invalid source line number"
        );
    }

    const std::size_t start =
        file.line_offsets[line - 1];

    std::size_t end =
        line < file.line_offsets.size()
        ? file.line_offsets[line]
        : file.content.size();

    // Remove LF or CRLF from the returned line.
    if (end > start && file.content[end - 1] == '\n') {
        --end;
    }

    if (end > start && file.content[end - 1] == '\r') {
        --end;
    }

    return std::string_view(file.content).substr(
        start, end - start
    );
}


std::string_view SourceManager::getSourceText(
    SourceRange range
) const {
    if (!isValidLocation(range.begin) ||
        !isValidLocation(range.end)) {
        throw std::out_of_range(
            "Invalid source range"
        );
    }

    if (range.begin.file_id != range.end.file_id) {
        throw std::invalid_argument(
            "Source range spans multiple files"
        );
    }

    if (range.begin.offset > range.end.offset) {
        throw std::invalid_argument(
            "Reversed source range"
        );
    }

    return getContent(range.begin.file_id).substr(
        range.begin.offset,
        range.end.offset - range.begin.offset
    );
}


// ============================================================
// Location formatting
// ============================================================

std::string SourceManager::formatLocation(
    SourceLocation loc
) const {
    const auto position = getLineColumn(loc);

    return std::string(getFilename(loc.file_id))
        + ":"
        + std::to_string(position.line)
        + ":"
        + std::to_string(position.column);
}

}
