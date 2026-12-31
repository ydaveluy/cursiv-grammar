# The grammar itself: every document under example/ parses clean.
add_executable(basic_grammar_test grammar_test.cpp)
target_link_libraries(basic_grammar_test PRIVATE basicCore cursiv::test)
target_compile_definitions(basic_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME basic_grammar_test COMMAND basic_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET basicLsp)
  add_executable(basic_references_test references_test.cpp)
  target_link_libraries(basic_references_test PRIVATE basicLsp cursiv::test)
  target_compile_definitions(basic_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}")
  add_test(NAME basic_references_test COMMAND basic_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET basic_cli)
  add_test(NAME basic_cli_test COMMAND basic_cli
           ${PROJECT_SOURCE_DIR}/example/hello.bas)
endif()
