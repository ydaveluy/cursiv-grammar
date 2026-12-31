# The grammar itself: every document of example/ parses clean.
add_executable(metamath_grammar_test grammar_test.cpp)
target_link_libraries(metamath_grammar_test PRIVATE metamathCore cursiv::test)
target_compile_definitions(metamath_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME metamath_grammar_test COMMAND metamath_grammar_test)

# How names link, and what the editor makes of those links.
if(TARGET metamathLsp)
  add_executable(metamath_references_test references_test.cpp)
  target_link_libraries(metamath_references_test
      PRIVATE metamathLsp cursiv::test)
  target_compile_definitions(metamath_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME metamath_references_test COMMAND metamath_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET metamath_cli)
  add_test(NAME metamath_cli_test COMMAND metamath_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/demo.mm)
endif()
