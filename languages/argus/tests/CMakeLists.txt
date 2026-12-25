# The grammar itself: every document parses, and one is read back for real
# field values.
add_executable(argus_grammar_test grammar_test.cpp)
target_link_libraries(argus_grammar_test PRIVATE argusCore cursiv::test)
target_compile_definitions(argus_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME argus_grammar_test COMMAND argus_grammar_test)

# ...and the command line reads one of the same documents.
if(TARGET argus_cli)
  add_test(NAME argus_cli_test COMMAND argus_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/statements.arg)
endif()
