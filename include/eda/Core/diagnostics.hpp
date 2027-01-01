// Define problem in users verilog design

#pragma once

#include "eda/Core/source_location.hpp"
#include "eda/Core/source_manager.hpp"

#include <string>
#include <vector>
#include <ostream>

namespace eda {

    enum class Severity {

        Note , 
        Warning,
        Error ,
        Fatal
    };


    struct Diagnostic{

        Severity severity;
        SourceLocation location;
        std::string message;


    };

    class DiagnosticEngine {

        public :
            explicit DiagnosticEngine(const SourceManager & sm)
             :source_manager_(sm) {}

             void report(
            Severity severity,
            SourceLocation location,
            std::string message
                    );

            void print(std::ostream& out) const;

            [[nodiscard]]
             bool hasErrors() const noexcept {
                return error_count_ > 0;
             }

             [[nodiscard]]
            std::size_t errorCount() const noexcept {
            return error_count_;
             }

             [[nodiscard]]
             std::size_t warningCount() const noexcept {
                return warning_count_;
                 }

              void clear();


        private : 
                 const SourceManager & source_manager_;
                 std::vector<Diagnostic> diagnostics_;

                 std::size_t error_count_ = 0;
                 std::size_t warning_count_ = 0;

                 static const char* severityName(Severity severity);


        




    };







}