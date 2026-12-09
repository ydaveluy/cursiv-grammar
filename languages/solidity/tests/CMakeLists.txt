# Unit tests skip Binaryen; CLI tools and benchmarks keep their normal flags.
if(CMAKE_SYSTEM_NAME STREQUAL "WASI")
  add_link_options(--no-wasm-opt)
endif()

# The grammar itself: every document under example/ parses clean and holds
# what it declares.
add_executable(solidity_grammar_test grammar_test.cpp)
target_link_libraries(solidity_grammar_test PRIVATE solidityCore cursiv::test)
target_compile_definitions(solidity_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME solidity_grammar_test COMMAND solidity_grammar_test)
set_tests_properties(solidity_grammar_test PROPERTIES TIMEOUT 60)

# ...and the command line reads one sample.
if(TARGET solidity_cli)
  add_test(NAME solidity_cli_test COMMAND solidity_cli
           ${PROJECT_SOURCE_DIR}/example/small_test.sol)
endif()
