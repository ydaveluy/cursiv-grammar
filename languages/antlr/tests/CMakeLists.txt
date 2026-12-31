# The grammar itself: every document under example/ parses as expected.
add_executable(antlr_grammar_test grammar_test.cpp)
target_link_libraries(antlr_grammar_test PRIVATE antlrCore cursiv::test)
target_compile_definitions(antlr_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
add_test(NAME antlr_grammar_test COMMAND antlr_grammar_test)

# How the names link, and what the editor makes of it.
if(TARGET antlrLsp)
  add_executable(antlr_references_test references_test.cpp)
  target_link_libraries(antlr_references_test PRIVATE antlrLsp cursiv::test)
  target_compile_definitions(antlr_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME antlr_references_test COMMAND antlr_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET antlr_cli)
  add_test(NAME antlr_cli_test COMMAND antlr_cli
           ${PROJECT_SOURCE_DIR}/example/ANTLRv4Parser.g4)
endif()
