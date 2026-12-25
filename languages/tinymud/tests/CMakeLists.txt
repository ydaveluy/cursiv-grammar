add_executable(tinymud_grammar_test grammar_test.cpp)
target_link_libraries(tinymud_grammar_test PRIVATE tinymudCore cursiv::test)
target_compile_definitions(tinymud_grammar_test PRIVATE
    CURSIV_LIGHTHOUSE="${PROJECT_SOURCE_DIR}/example/lighthouse.tinymud"
    CURSIV_EXAMPLE1="${PROJECT_SOURCE_DIR}/example/example1.tinymud"
    CURSIV_ADMIN="${CMAKE_CURRENT_SOURCE_DIR}/admin.tinymud"
    CURSIV_ACTIONS="${CMAKE_CURRENT_SOURCE_DIR}/actions.tinymud"
    CURSIV_NEGATIVE_BLANK_LINE="${PROJECT_SOURCE_DIR}/tests/negative/blank-line.tinymud")
add_test(NAME tinymud_grammar_test COMMAND tinymud_grammar_test)

# ...and the command line reads one example too.
if(TARGET tinymud_cli)
  add_test(NAME tinymud_cli_test COMMAND tinymud_cli
           ${PROJECT_SOURCE_DIR}/example/example1.tinymud)
endif()
