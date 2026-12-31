# The grammar itself: every example under example/ parses clean.
add_executable(objc_grammar_test grammar_test.cpp)
target_link_libraries(objc_grammar_test PRIVATE objcCore cursiv::test)
target_compile_definitions(objc_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
add_test(NAME objc_grammar_test COMMAND objc_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET objcLsp)
  add_executable(objc_references_test references_test.cpp)
  target_link_libraries(objc_references_test PRIVATE objcLsp cursiv::test)
  add_test(NAME objc_references_test COMMAND objc_references_test)
endif()

# ...and the command line reads one of the same examples.
if(TARGET objc_cli)
  add_test(NAME objc_cli_test COMMAND objc_cli
           ${PROJECT_SOURCE_DIR}/example/Enums.m)
endif()
