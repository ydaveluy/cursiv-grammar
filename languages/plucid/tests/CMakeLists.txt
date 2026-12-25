# The grammar itself: every document parses, and those under tests/ are read
# back field by field.
add_executable(plucid_grammar_test grammar_test.cpp)
target_link_libraries(plucid_grammar_test PRIVATE plucidCore cursiv::test)
target_compile_definitions(plucid_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME plucid_grammar_test COMMAND plucid_grammar_test)

# ...and the command line reads one of the same documents.
if(TARGET plucid_cli)
  add_test(NAME plucid_cli_test COMMAND plucid_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/arithmetic.plu)
endif()
