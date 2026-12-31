# The grammar itself: every example parses clean into a Program.
add_executable(flowmatic_grammar_test grammar_test.cpp)
target_link_libraries(flowmatic_grammar_test PRIVATE flowmaticCore cursiv::test)
target_compile_definitions(flowmatic_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME flowmatic_grammar_test COMMAND flowmatic_grammar_test)

# ...and the command line reads one of the same examples.
if(TARGET flowmatic_cli)
  add_test(NAME flowmatic_cli_test COMMAND flowmatic_cli
           ${PROJECT_SOURCE_DIR}/example/example1.flowmatic)
endif()

# How operations and files link, and what the editor makes of it.
if(TARGET flowmaticLsp)
  add_executable(flowmatic_references_test references_test.cpp)
  target_link_libraries(flowmatic_references_test PRIVATE flowmaticLsp cursiv::test)
  target_compile_definitions(flowmatic_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME flowmatic_references_test COMMAND flowmatic_references_test)
endif()
