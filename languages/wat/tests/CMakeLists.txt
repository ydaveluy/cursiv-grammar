add_executable(wat_grammar_test grammar_test.cpp)
target_link_libraries(wat_grammar_test PRIVATE watCore cursiv::test)
target_compile_definitions(wat_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME wat_grammar_test COMMAND wat_grammar_test)

# How `$name`s link, and what the editor makes of those links.
if(TARGET watLsp)
  add_executable(wat_references_test references_test.cpp)
  target_link_libraries(wat_references_test PRIVATE watLsp cursiv::test)
  target_compile_definitions(wat_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME wat_references_test COMMAND wat_references_test)
endif()

# ...and the command line reads one document from the same corpus.
if(TARGET wat_cli)
  add_test(NAME wat_cli_test COMMAND wat_cli
           ${PROJECT_SOURCE_DIR}/example/shared1.wat)
endif()
