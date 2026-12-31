add_executable(cto_grammar_test grammar_test.cpp)
target_link_libraries(cto_grammar_test PRIVATE ctoCore cursiv::test)
target_compile_definitions(cto_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME cto_grammar_test COMMAND cto_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET ctoLsp)
  add_executable(cto_references_test references_test.cpp)
  target_link_libraries(cto_references_test PRIVATE ctoLsp cursiv::test)
  target_compile_definitions(cto_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME cto_references_test COMMAND cto_references_test)
endif()

# ...and the command line reads one document of the corpus.
if(TARGET cto_cli)
  add_test(NAME cto_cli_test COMMAND cto_cli
           ${PROJECT_SOURCE_DIR}/example/car.cto)
endif()
