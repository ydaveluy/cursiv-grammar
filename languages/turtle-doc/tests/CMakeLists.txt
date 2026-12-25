# Every document parses: the example, and those under tests/, which are read
# back.
add_executable(turtledoc_grammar_test grammar_test.cpp)
target_link_libraries(turtledoc_grammar_test PRIVATE turtledocCore cursiv::test)
target_compile_definitions(turtledoc_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME turtledoc_grammar_test COMMAND turtledoc_grammar_test)

# ...and the command line reads one of the same documents.
if(TARGET turtledoc_cli)
  add_test(NAME turtledoc_cli_test COMMAND turtledoc_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/features.ttl)
endif()
