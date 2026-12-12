// The metamath language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "metamath/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      metamath::MetamathSharedServices>(
      argc, argv, "metamath-lsp", &metamath::register_lsp_services);
}
