# The lane of this language: one binary, the example directory is where its
# corpus is read from.
add_executable(bibtex_grammar_test grammar_test.cpp)
target_link_libraries(bibtex_grammar_test PRIVATE bibtexCore cursiv::test)
target_compile_definitions(bibtex_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME bibtex_grammar_test COMMAND bibtex_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET bibtexLsp)
  add_executable(bibtex_references_test references_test.cpp)
  target_link_libraries(bibtex_references_test PRIVATE bibtexLsp cursiv::test)
  target_compile_definitions(bibtex_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME bibtex_references_test COMMAND bibtex_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET bibtex_cli)
  add_test(NAME bibtex_cli_test COMMAND bibtex_cli
           ${PROJECT_SOURCE_DIR}/example/references.bib)
endif()
