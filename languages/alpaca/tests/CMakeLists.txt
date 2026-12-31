# The grammar itself: every document of example/ parses clean.
add_executable(alpaca_grammar_test grammar_test.cpp)
target_link_libraries(alpaca_grammar_test PRIVATE alpacaCore cursiv::test)
target_compile_definitions(alpaca_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME alpaca_grammar_test COMMAND alpaca_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET alpacaLsp)
  add_executable(alpaca_references_test references_test.cpp)
  target_link_libraries(alpaca_references_test PRIVATE alpacaLsp cursiv::test)
  target_compile_definitions(alpaca_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME alpaca_references_test COMMAND alpaca_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET alpaca_cli)
  add_test(NAME alpaca_cli_test COMMAND alpaca_cli
           ${PROJECT_SOURCE_DIR}/example/conway.alp)
endif()
