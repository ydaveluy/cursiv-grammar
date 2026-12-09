# Unit tests skip Binaryen; CLI tools and benchmarks keep their normal flags.
if(CMAKE_SYSTEM_NAME STREQUAL "WASI")
  add_link_options(--no-wasm-opt)
endif()

# The grammar itself: every corpus document parses, and two are read back
# field by field.
add_executable(provn_grammar_test grammar_test.cpp)
target_link_libraries(provn_grammar_test PRIVATE provnCore cursiv::test)
target_compile_definitions(provn_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_FEATURES_SAMPLE="${CMAKE_CURRENT_SOURCE_DIR}/features.provn"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME provn_grammar_test COMMAND provn_grammar_test)

# ...and the command line reads one document from the same corpus.
if(TARGET provn_cli)
  add_test(NAME provn_cli_test COMMAND provn_cli
           ${PROJECT_SOURCE_DIR}/example/example4.provn)
endif()
