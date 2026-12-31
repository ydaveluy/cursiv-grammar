# The grammar itself: every corpus document parses clean, and res_proof.spass
# is read back field by field.
add_executable(spass_grammar_test grammar_test.cpp)
target_link_libraries(spass_grammar_test PRIVATE spassCore cursiv::test)
target_compile_definitions(spass_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example"
    CURSIV_FEATURES_SAMPLE="${CMAKE_CURRENT_SOURCE_DIR}/features.spass")
add_test(NAME spass_grammar_test COMMAND spass_grammar_test)

# How names link, and what the editor makes of it.
if(TARGET spassLsp)
  add_executable(spass_references_test references_test.cpp)
  target_link_libraries(spass_references_test PRIVATE spassLsp cursiv::test)
  target_compile_definitions(spass_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME spass_references_test COMMAND spass_references_test)
endif()

# ...and the command line reads one document from the same corpus.
if(TARGET spass_cli)
  add_test(NAME spass_cli_test COMMAND spass_cli
           ${PROJECT_SOURCE_DIR}/example/res_proof.spass)
endif()
