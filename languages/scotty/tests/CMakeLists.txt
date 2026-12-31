# The grammar itself: every example parses, and each tree holds a Model.
add_executable(scotty_grammar_test grammar_test.cpp)
target_link_libraries(scotty_grammar_test PRIVATE scottyCore cursiv::test)
target_compile_definitions(scotty_grammar_test PRIVATE
    CURSIV_EXAMPLE_1="${PROJECT_SOURCE_DIR}/example/example1.scotty"
    CURSIV_EXAMPLE_2="${CMAKE_CURRENT_SOURCE_DIR}/demo.scotty")
add_test(NAME scotty_grammar_test COMMAND scotty_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET scottyLsp)
  add_executable(scotty_references_test references_test.cpp)
  target_link_libraries(scotty_references_test PRIVATE scottyLsp cursiv::test)
  target_compile_definitions(scotty_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME scotty_references_test COMMAND scotty_references_test)
endif()

# ...and the command line reads one of the same samples.
if(TARGET scotty_cli)
  add_test(NAME scotty_cli_test COMMAND scotty_cli
           ${PROJECT_SOURCE_DIR}/example/example1.scotty)
endif()
