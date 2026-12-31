# The grammar itself: every document under example/ parses clean.
add_executable(thrift_grammar_test grammar_test.cpp)
target_link_libraries(thrift_grammar_test PRIVATE thriftCore cursiv::test)
target_compile_definitions(thrift_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME thrift_grammar_test COMMAND thrift_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET thriftLsp)
  add_executable(thrift_references_test references_test.cpp)
  target_link_libraries(thrift_references_test PRIVATE thriftLsp cursiv::test)
  target_compile_definitions(thrift_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME thrift_references_test COMMAND thrift_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET thrift_cli)
  add_test(NAME thrift_cli_test COMMAND thrift_cli
           ${PROJECT_SOURCE_DIR}/example/literal.thrift)
endif()
