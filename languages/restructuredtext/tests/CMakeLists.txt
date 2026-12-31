# The upstream corpus is empty, so every sample lives here rather than
# under `example/`.

add_executable(restructuredtext_grammar_test grammar_test.cpp)
target_link_libraries(restructuredtext_grammar_test
    PRIVATE restructuredtextCore cursiv::test)
target_compile_definitions(restructuredtext_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_SECTIONS_SAMPLE="${CMAKE_CURRENT_SOURCE_DIR}/sections.rst"
    CURSIV_INLINE_SAMPLE="${CMAKE_CURRENT_SOURCE_DIR}/inline.rst")
add_test(NAME restructuredtext_grammar_test COMMAND restructuredtext_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET restructuredtextLsp)
  add_executable(restructuredtext_references_test references_test.cpp)
  target_link_libraries(restructuredtext_references_test
      PRIVATE restructuredtextLsp cursiv::test)
  target_compile_definitions(restructuredtext_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME restructuredtext_references_test
           COMMAND restructuredtext_references_test)
endif()

# ...and the command line reads one of the same samples.
if(TARGET restructuredtext_cli)
  add_test(NAME restructuredtext_cli_test COMMAND restructuredtext_cli
           ${CMAKE_CURRENT_SOURCE_DIR}/sections.rst)
endif()
