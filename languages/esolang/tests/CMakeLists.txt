# The grammar itself: the corpus example and a hand-written document
# exercising every construct of the language.
add_executable(lolcode_grammar_test grammar_test.cpp)
target_link_libraries(lolcode_grammar_test PRIVATE lolcodeCore cursiv::test)
target_compile_definitions(lolcode_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME lolcode_grammar_test COMMAND lolcode_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET lolcodeLsp)
  add_executable(lolcode_references_test references_test.cpp)
  target_link_libraries(lolcode_references_test PRIVATE lolcodeLsp cursiv::test)
  target_compile_definitions(lolcode_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
      CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  add_test(NAME lolcode_references_test COMMAND lolcode_references_test)
endif()

# ...and the command line reads the corpus sample.
if(TARGET lolcode_cli)
  add_test(NAME lolcode_cli_test COMMAND lolcode_cli
           ${PROJECT_SOURCE_DIR}/example/hai.lol)
endif()
