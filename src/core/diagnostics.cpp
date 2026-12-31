#include "include/eda/Core/diagnostics.hpp"
#include <utility>

namespace eda {
const char* DiagnosticEngine::severityName(
    Severity severity
) {
    switch (severity) {
        case Severity::Note:    return "note";
        case Severity::Warning: return "warning";
        case Severity::Error:   return "error";
        case Severity::Fatal:   return "fatal";
    }

    return "unknown";
}

void DiagnosticEngine::report(
    Severity severity,
    SourceLocation location,
    std::string message
) {
    diagnostics_.push_back({
        severity,
        location,
        std::move(message)
    });

    if (severity == Severity::Error ||
        severity == Severity::Fatal) {
        ++error_count_;
    }

    if (severity == Severity::Warning) {
        ++warning_count_;
    }
}


void DiagnosticEngine::print(

std::ostream&out;
)
const {
    for (const auto& diag : diagnostics_) {

        if (source_manager_.isValidLocation(diag.location)) {
            out << source_manager_.formatLocation(
                diag.location
            ) << ": ";
        }

        out << severityName(diag.severity)
            << ": "
            << diag.message
            << '\n';

        if (source_manager_.isValidLocation(diag.location)) {
            auto pos = source_manager_.getLineColumn(
                diag.location
            );

            out << source_manager_.getLineText(
                diag.location.file_id,
                pos.line
            ) << '\n';

            out << std::string(pos.column - 1, ' ')
                << "^\n";
        }
    }
}

void DiagnosticEngine::clear() {
    diagnostics_.clear();
    error_count_ = 0;
    warning_count_ = 0;
}


}
