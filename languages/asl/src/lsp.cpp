// The asl language server. The editor starts it and talks to it
// over standard input and output.

#include "asl/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<asl::AslSharedServices>(
      argc, argv, "asl-lsp", &asl::register_lsp_services);
}
