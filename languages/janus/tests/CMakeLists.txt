# The grammar itself: every example parses, and a handful of shapes are pinned.
add_executable(janus_grammar_test grammar_test.cpp)
target_link_libraries(janus_grammar_test PRIVATE janusCore cursiv::test)
target_compile_definitions(janus_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME janus_grammar_test COMMAND janus_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET janusLsp)
  add_executable(janus_references_test references_test.cpp)
  target_link_libraries(janus_references_test PRIVATE janusLsp cursiv::test)
  target_compile_definitions(janus_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME janus_references_test COMMAND janus_references_test)
endif()

# ...and the command line reads one of the same examples.
if(TARGET janus_cli)
  add_test(NAME janus_cli_test COMMAND janus_cli
           ${PROJECT_SOURCE_DIR}/example/example1.janus)
endif()
