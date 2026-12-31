# The grammar itself: a few shapes exercised directly, and the whole corpus.
add_executable(protobuf_grammar_test grammar_test.cpp)
target_link_libraries(protobuf_grammar_test PRIVATE protobufCore cursiv::test)
target_compile_definitions(protobuf_grammar_test PRIVATE
    CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}"
    CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME protobuf_grammar_test COMMAND protobuf_grammar_test)

# ...and the command line reads one document from the same corpus.
if(TARGET protobuf_cli)
  add_test(NAME protobuf_cli_test COMMAND protobuf_cli
           ${PROJECT_SOURCE_DIR}/example/helloworld.proto)
endif()

add_executable(protobuf_number_test number_test.cpp)
target_link_libraries(protobuf_number_test PRIVATE protobufCore cursiv::test)
target_compile_definitions(protobuf_number_test PRIVATE CURSIV_TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME protobuf_number_test COMMAND protobuf_number_test)

# How names link, and what the editor makes of it.
if(TARGET protobufLsp)
  add_executable(protobuf_references_test references_test.cpp)
  target_link_libraries(protobuf_references_test PRIVATE protobufLsp cursiv::test)
  target_compile_definitions(protobuf_references_test PRIVATE
      CURSIV_EXAMPLE_DIR="${PROJECT_SOURCE_DIR}/example")
  add_test(NAME protobuf_references_test COMMAND protobuf_references_test)
endif()
