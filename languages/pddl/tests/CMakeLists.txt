# The grammar itself: every document parses clean, and real field values read
# back correctly.
add_executable(pddl_grammar_test grammar_test.cpp)
target_link_libraries(pddl_grammar_test PRIVATE pddlCore cursiv::test)
target_compile_definitions(pddl_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME pddl_grammar_test COMMAND pddl_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET pddlLsp)
  add_executable(pddl_references_test references_test.cpp)
  target_link_libraries(pddl_references_test PRIVATE pddlLsp cursiv::test)
  target_compile_definitions(pddl_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
      CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
  add_test(NAME pddl_references_test COMMAND pddl_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET pddl_cli)
  add_test(NAME pddl_cli_test COMMAND pddl_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/blocksworld-domain.pddl)
endif()
