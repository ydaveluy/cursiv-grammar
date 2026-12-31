# The grammar itself: every file of example/ parses clean.
add_executable(lisa_grammar_test grammar_test.cpp)
target_link_libraries(lisa_grammar_test PRIVATE lisaCore cursiv::test)
target_compile_definitions(lisa_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME lisa_grammar_test COMMAND lisa_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET lisaLsp)
  add_executable(lisa_references_test references_test.cpp)
  target_link_libraries(lisa_references_test PRIVATE lisaLsp cursiv::test)
  target_compile_definitions(lisa_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME lisa_references_test COMMAND lisa_references_test)
endif()

# ...and the command line reads one of the same samples.
if(TARGET lisa_cli)
  add_test(NAME lisa_cli_test COMMAND lisa_cli
           ${PROJECT_SOURCE_DIR}/example/example1.lisa)
endif()
