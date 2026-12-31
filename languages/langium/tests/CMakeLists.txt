# The grammar itself: every corpus document parses clean, plus a document of
# ours exercising constructs the corpus never uses.
add_executable(langium_grammar_test grammar_test.cpp)
target_link_libraries(langium_grammar_test PRIVATE langiumCore cursiv::test)
target_compile_definitions(langium_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME langium_grammar_test COMMAND langium_grammar_test)

# ...and the command line reads one document from the same corpus.
if(TARGET langium_cli)
  add_test(NAME langium_cli_test COMMAND langium_cli
           ${PROJECT_SOURCE_DIR}/example/sql.langium)
endif()

# How rule calls and type names link, and what the editor makes of it.
if(TARGET langiumLsp)
  add_executable(langium_references_test references_test.cpp)
  target_link_libraries(langium_references_test PRIVATE langiumLsp cursiv::test)
  target_compile_definitions(langium_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME langium_references_test COMMAND langium_references_test)
endif()
