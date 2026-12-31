# The grammar itself: every example parses, and the tree holds what it declares.
add_executable(pegen_grammar_test grammar_test.cpp)
target_link_libraries(pegen_grammar_test PRIVATE pegenCore cursiv::test)
target_compile_definitions(pegen_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME pegen_grammar_test COMMAND pegen_grammar_test)

# How rule names link, and what the editor makes of it.
if(TARGET pegenLsp)
  add_executable(pegen_references_test references_test.cpp)
  target_link_libraries(pegen_references_test PRIVATE pegenLsp cursiv::test)
  target_compile_definitions(pegen_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME pegen_references_test COMMAND pegen_references_test)
endif()

# ...and the command line reads one of the same samples.
if(TARGET pegen_cli)
  add_test(NAME pegen_cli_test COMMAND pegen_cli
           ${PROJECT_SOURCE_DIR}/example/python-10.gram)
endif()
