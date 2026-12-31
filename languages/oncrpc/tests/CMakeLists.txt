# The grammar itself: every example parses, and the sample holds what it declares.
add_executable(oncrpc_grammar_test grammar_test.cpp)
target_link_libraries(oncrpc_grammar_test PRIVATE oncrpcCore cursiv::test)
target_compile_definitions(oncrpc_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_SAMPLE="${PROJECT_SOURCE_DIR}/example/CalculatorService.x"
    CURSIV_EXAMPLE_TYPES="${CMAKE_CURRENT_SOURCE_DIR}/types.x")
add_test(NAME oncrpc_grammar_test COMMAND oncrpc_grammar_test)

# How names link, and what the editor makes of those links.
if(TARGET oncrpcLsp)
  add_executable(oncrpc_references_test references_test.cpp)
  target_link_libraries(oncrpc_references_test PRIVATE oncrpcLsp cursiv::test)
  target_compile_definitions(oncrpc_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME oncrpc_references_test COMMAND oncrpc_references_test)
endif()

# ...and the command line reads the same sample.
if(TARGET oncrpc_cli)
  add_test(NAME oncrpc_cli_test COMMAND oncrpc_cli
           ${PROJECT_SOURCE_DIR}/example/CalculatorService.x)
endif()
