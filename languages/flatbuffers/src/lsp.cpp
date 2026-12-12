// The flatbuffers language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "flatbuffers/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      flatbuffers::FlatbuffersSharedServices>(
      argc, argv, "flatbuffers-lsp", &flatbuffers::register_lsp_services);
}
