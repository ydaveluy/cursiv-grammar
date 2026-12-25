# The grammar itself: the example and every coverage document parse, and
# the tree holds what it declares.
add_executable(aspectj_grammar_test grammar_test.cpp)
target_link_libraries(aspectj_grammar_test PRIVATE aspectjCore cursiv::test)
target_compile_definitions(aspectj_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME aspectj_grammar_test COMMAND aspectj_grammar_test)

# ...and the command line reads one of the same documents.
if(TARGET aspectj_cli)
  add_test(NAME aspectj_cli_test COMMAND aspectj_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/aspects.aj)
endif()
