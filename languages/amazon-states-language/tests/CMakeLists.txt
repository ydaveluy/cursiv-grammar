# The grammar itself: every corpus example parses clean, plus a document of
# this port's own for fields the corpus never reaches.
add_executable(amazonstateslanguage_grammar_test grammar_test.cpp)
target_link_libraries(amazonstateslanguage_grammar_test PRIVATE amazonstateslanguageCore cursiv::test cursiv::lsp)
target_compile_definitions(amazonstateslanguage_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME amazonstateslanguage_grammar_test COMMAND amazonstateslanguage_grammar_test)

# How state names link, and what the editor makes of it.
if(TARGET amazonstateslanguageLsp)
  add_executable(amazonstateslanguage_references_test references_test.cpp)
  target_link_libraries(amazonstateslanguage_references_test PRIVATE amazonstateslanguageLsp cursiv::test)
  target_compile_definitions(amazonstateslanguage_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME amazonstateslanguage_references_test COMMAND amazonstateslanguage_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET amazonstateslanguage_cli)
  add_test(NAME amazonstateslanguage_cli_test COMMAND amazonstateslanguage_cli
           ${PROJECT_SOURCE_DIR}/example/choice_state.asl)
endif()
