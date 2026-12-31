# The grammar itself: every document parses, and the tree holds what it
# declares.
add_executable(bison_grammar_test grammar_test.cpp)
target_link_libraries(bison_grammar_test PRIVATE bisonCore cursiv::test)
target_compile_definitions(bison_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME bison_grammar_test COMMAND bison_grammar_test)

# How symbols link, and what the editor makes of it.
if(TARGET bisonLsp)
  add_executable(bison_references_test references_test.cpp)
  target_link_libraries(bison_references_test PRIVATE bisonLsp cursiv::test)
  target_compile_definitions(bison_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME bison_references_test COMMAND bison_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET bison_cli)
  add_test(NAME bison_cli_test COMMAND bison_cli
           ${PROJECT_SOURCE_DIR}/example/calc.y)
endif()
