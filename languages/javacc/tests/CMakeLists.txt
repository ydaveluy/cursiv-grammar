# The grammar itself: every document parses, and the tree holds what it
# declares.
add_executable(javacc_grammar_test grammar_test.cpp)
target_link_libraries(javacc_grammar_test PRIVATE javaccCore cursiv::test)
target_compile_definitions(javacc_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME javacc_grammar_test COMMAND javacc_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET javaccLsp)
  add_executable(javacc_references_test references_test.cpp)
  target_link_libraries(javacc_references_test PRIVATE javaccLsp cursiv::test)
  target_compile_definitions(javacc_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME javacc_references_test COMMAND javacc_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET javacc_cli)
  add_test(NAME javacc_cli_test COMMAND javacc_cli
           ${PROJECT_SOURCE_DIR}/example/Simple1.jj)
endif()
