# The grammar itself: every document under tests/ and example/ parses clean.
add_executable(dcm_grammar_test grammar_test.cpp)
target_link_libraries(dcm_grammar_test PRIVATE dcmCore cursiv::test)
target_compile_definitions(dcm_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME dcm_grammar_test COMMAND dcm_grammar_test)

# ...and the command line reads one of the same documents.
if(TARGET dcm_cli)
  add_test(NAME dcm_cli_test COMMAND dcm_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/kennwert.dcm)
endif()
