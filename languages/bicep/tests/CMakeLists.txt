add_executable(bicep_grammar_test grammar_test.cpp)
target_link_libraries(bicep_grammar_test PRIVATE bicepCore cursiv::test)
target_compile_definitions(bicep_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME bicep_grammar_test COMMAND bicep_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET bicepLsp)
  add_executable(bicep_references_test references_test.cpp)
  target_link_libraries(bicep_references_test PRIVATE bicepLsp cursiv::test)
  target_compile_definitions(bicep_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME bicep_references_test COMMAND bicep_references_test)
endif()

# ...and the command line reads one corpus sample.
if(TARGET bicep_cli)
  add_test(NAME bicep_cli_test COMMAND bicep_cli
           ${PROJECT_SOURCE_DIR}/example/program.bicep)
endif()
