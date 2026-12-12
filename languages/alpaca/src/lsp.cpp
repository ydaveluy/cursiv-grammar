// The alpaca language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "alpaca/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      alpaca::AlpacaSharedServices>(
      argc, argv, "alpaca-lsp", &alpaca::register_lsp_services);
}
