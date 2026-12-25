# The grammar itself: the documents under tests/ and the example parse, and
# their trees hold what they declare.
add_executable(sharc_grammar_test grammar_test.cpp)
target_link_libraries(sharc_grammar_test PRIVATE sharcCore cursiv::test)
target_compile_definitions(sharc_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME sharc_grammar_test COMMAND sharc_grammar_test)

# ...and the command line reads one of the same documents.
if(TARGET sharc_cli)
  add_test(NAME sharc_cli_test COMMAND sharc_cli
           ${PROJECT_SOURCE_DIR}/tests/instructions.dsp)
endif()
