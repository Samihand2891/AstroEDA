file(MAKE_DIRECTORY "${TEST_DIRECTORY}")
file(WRITE "${TEST_DIRECTORY}/top.v" "module top; endmodule\n")
file(WRITE "${TEST_DIRECTORY}/config.json" [=[
{
    "design": {"top_module": "top", "verilog_files": ["top.v"]},
    "logging": {"file": "run.log"}
}
]=])

execute_process(
    COMMAND "${ASTROEDA}" "${TEST_DIRECTORY}/config.json"
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
)
if(NOT status STREQUAL "0" OR NOT errors MATCHES "Configuration loaded" OR
   NOT errors MATCHES "\\[Frontend\\].*top\\.v")
    message(FATAL_ERROR "Startup failed (exit ${status}): ${output}${errors}")
endif()
file(READ "${TEST_DIRECTORY}/run.log" log)
if(NOT log STREQUAL errors)
    message(FATAL_ERROR "Console and file logs differ")
endif()

file(WRITE "${TEST_DIRECTORY}/invalid.json" [=[
{"design": {"top_module": "top", "verilog_files": ["missing.v"]}}
]=])
execute_process(
    COMMAND "${ASTROEDA}" "${TEST_DIRECTORY}/invalid.json"
    RESULT_VARIABLE status
    ERROR_VARIABLE errors
)
if(NOT status STREQUAL "1" OR NOT errors MATCHES "Verilog file not found: .*missing\\.v")
    message(FATAL_ERROR "Expected a missing RTL error (exit ${status}): ${errors}")
endif()
