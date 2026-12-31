# The grammar itself: every document under example/ parses, and each holds
# what it declares.
add_executable(mckeemanform_grammar_test grammar_test.cpp)
target_link_libraries(mckeemanform_grammar_test PRIVATE mckeemanformCore cursiv::test)
target_compile_definitions(mckeemanform_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME mckeemanform_grammar_test COMMAND mckeemanform_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET mckeemanformLsp)
  add_executable(mckeemanform_references_test references_test.cpp)
  target_link_libraries(mckeemanform_references_test PRIVATE mckeemanformLsp cursiv::test)
  target_compile_definitions(mckeemanform_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME mckeemanform_references_test COMMAND mckeemanform_references_test)
endif()

# ...and the command line reads one of the same documents.
if(TARGET mckeemanform_cli)
  add_test(NAME mckeemanform_cli_test COMMAND mckeemanform_cli
           ${PROJECT_SOURCE_DIR}/example/mckeeman.mckeemanform)
endif()
