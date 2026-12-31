# The grammar itself: the corpus parses, and the tree holds what it declares.
add_executable(kquery_grammar_test grammar_test.cpp)
target_link_libraries(kquery_grammar_test PRIVATE kqueryCore cursiv::test)
target_compile_definitions(kquery_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME kquery_grammar_test COMMAND kquery_grammar_test)

# How names link, and what the editor makes of those links.
if(TARGET kqueryLsp)
  add_executable(kquery_references_test references_test.cpp)
  target_link_libraries(kquery_references_test PRIVATE kqueryLsp cursiv::test)
  target_compile_definitions(kquery_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME kquery_references_test COMMAND kquery_references_test)
endif()

# ...and the command line reads one corpus file.
if(TARGET kquery_cli)
  add_test(NAME kquery_cli_test COMMAND kquery_cli
           ${PROJECT_SOURCE_DIR}/example/test6.kquery)
endif()
