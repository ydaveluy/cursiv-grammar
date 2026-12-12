// The protobuf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "protobuf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      protobuf::ProtobufSharedServices>(
      argc, argv, "protobuf-lsp", &protobuf::register_lsp_services);
}
