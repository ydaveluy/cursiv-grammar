// The pl0 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pl0/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pl0::Pl0SharedServices>(
      argc, argv, "pl0-lsp", &pl0::register_lsp_services);
}
