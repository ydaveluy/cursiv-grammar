# Unit tests skip Binaryen; CLI tools and benchmarks keep their normal flags.
if(CMAKE_SYSTEM_NAME STREQUAL "WASI")
  add_link_options(--no-wasm-opt)
endif()

file(GLOB _samples CONFIGURE_DEPENDS
    ${PROJECT_SOURCE_DIR}/example/*.dl
    ${CMAKE_CURRENT_SOURCE_DIR}/*.dl)
list(JOIN _samples "," _samples_joined)

# The grammar itself: every sample parses, and the tree holds a Program.
add_executable(datalog_grammar_test grammar_test.cpp)
target_link_libraries(datalog_grammar_test PRIVATE datalogCore cursiv::test)
target_compile_definitions(datalog_grammar_test PRIVATE
    "CURSIV_SAMPLES=\"${_samples_joined}\""
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME datalog_grammar_test COMMAND datalog_grammar_test)

# ...and the command line reads one of the same samples.
if(TARGET datalog_cli)
  add_test(NAME datalog_cli_test COMMAND datalog_cli
           ${PROJECT_SOURCE_DIR}/example/example1.dl)
endif()
