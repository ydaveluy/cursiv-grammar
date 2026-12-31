# The grammar itself: every example parses clean into a Prog.
add_executable(guido_grammar_test grammar_test.cpp)
target_link_libraries(guido_grammar_test PRIVATE guidoCore cursiv::test)
target_compile_definitions(guido_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME guido_grammar_test COMMAND guido_grammar_test)

# How variables link, and what the editor makes of it.
if(TARGET guidoLsp)
  add_executable(guido_references_test references_test.cpp)
  target_link_libraries(guido_references_test PRIVATE guidoLsp cursiv::test)
  target_compile_definitions(guido_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
      CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  add_test(NAME guido_references_test COMMAND guido_references_test)
endif()

# ...and the command line reads one example.
if(TARGET guido_cli)
  add_test(NAME guido_cli_test COMMAND guido_cli
           ${PROJECT_SOURCE_DIR}/example/example1.gmn)
endif()
