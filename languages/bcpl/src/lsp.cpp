// The bcpl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "bcpl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      bcpl::BcplSharedServices>(
      argc, argv, "bcpl-lsp", &bcpl::register_lsp_services);
}
