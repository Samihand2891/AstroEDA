#include "eda/Core/diagnostics.hpp"

#include <gtest/gtest.h>
#include <sstream>

class DiagnosticsTest : public testing::Test {
protected:
    eda::SourceManager sources;
    eda::DiagnosticEngine diagnostics{sources};
};

TEST_F(DiagnosticsTest, CountsErrors) {
    diagnostics.report(eda::Severity::Error, {}, "syntax error");
    EXPECT_TRUE(diagnostics.hasErrors());
    EXPECT_EQ(diagnostics.errorCount(), 1u);
    EXPECT_EQ(diagnostics.warningCount(), 0u);
}

TEST_F(DiagnosticsTest, CountsWarningsButNotNotes) {
    diagnostics.report(eda::Severity::Warning, {}, "width mismatch");
    diagnostics.report(eda::Severity::Note, {}, "additional context");
    EXPECT_FALSE(diagnostics.hasErrors());
    EXPECT_EQ(diagnostics.warningCount(), 1u);
}

TEST_F(DiagnosticsTest, CountsFatalAsError) {
    diagnostics.report(eda::Severity::Fatal, {}, "cannot continue");
    EXPECT_TRUE(diagnostics.hasErrors());
    EXPECT_EQ(diagnostics.errorCount(), 1u);
}

TEST_F(DiagnosticsTest, PrintsLocationSourceLineAndCaret) {
    const auto id = sources.addVirtualFile("top.v", "module top;\n  wire a\nendmodule\n");
    diagnostics.report(eda::Severity::Error, sources.getLocation(id, 19), "expected semicolon");

    std::ostringstream output;
    diagnostics.print(output);
    EXPECT_EQ(output.str(), "top.v:2:8: error: expected semicolon\n"
                            "  wire a\n"
                            "       ^\n");
}

TEST_F(DiagnosticsTest, PrintsMessagesWithoutValidLocation) {
    const auto id = sources.addVirtualFile("top.v", "wire a;");
    diagnostics.report(eda::Severity::Note, {}, "startup");
    diagnostics.report(eda::Severity::Warning, {id, 100}, "invalid source offset");

    std::ostringstream output;
    diagnostics.print(output);
    EXPECT_EQ(output.str(), "note: startup\nwarning: invalid source offset\n");
}

TEST_F(DiagnosticsTest, ClearResetsCountsAndMessages) {
    diagnostics.report(eda::Severity::Error, {}, "error");
    diagnostics.report(eda::Severity::Warning, {}, "warning");
    diagnostics.clear();

    std::ostringstream output;
    diagnostics.print(output);
    EXPECT_FALSE(diagnostics.hasErrors());
    EXPECT_EQ(diagnostics.errorCount(), 0u);
    EXPECT_EQ(diagnostics.warningCount(), 0u);
    EXPECT_TRUE(output.str().empty());
}
