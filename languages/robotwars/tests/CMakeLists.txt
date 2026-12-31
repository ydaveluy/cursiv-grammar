add_executable(robotwars_grammar_test grammar_test.cpp)
target_link_libraries(robotwars_grammar_test PRIVATE robotwarsCore cursiv::test)
target_compile_definitions(robotwars_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME robotwars_grammar_test COMMAND robotwars_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET robotwarsLsp)
  add_executable(robotwars_references_test references_test.cpp)
  target_link_libraries(robotwars_references_test PRIVATE robotwarsLsp cursiv::test)
  target_compile_definitions(robotwars_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME robotwars_references_test COMMAND robotwars_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET robotwars_cli)
  add_test(NAME robotwars_cli_test COMMAND robotwars_cli
           ${PROJECT_SOURCE_DIR}/example/scanner.robotwars)
endif()
