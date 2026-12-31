# The grammar itself: every document under example/ parses clean, and one
# pattern is read back field by field.
add_executable(pcre_grammar_test grammar_test.cpp)
target_link_libraries(pcre_grammar_test PRIVATE pcreCore cursiv::test)
target_compile_definitions(pcre_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME pcre_grammar_test COMMAND pcre_grammar_test)

# ...and the command line reads one of them.
if(TARGET pcre_cli)
  add_test(NAME pcre_cli_test COMMAND pcre_cli
           ${PROJECT_SOURCE_DIR}/example/example1.pcre)
endif()

# How group names link, and what the editor makes of it.
if(TARGET pcreLsp)
  add_executable(pcre_references_test references_test.cpp)
  target_link_libraries(pcre_references_test PRIVATE pcreLsp cursiv::test)
  target_compile_definitions(pcre_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME pcre_references_test COMMAND pcre_references_test)
endif()
