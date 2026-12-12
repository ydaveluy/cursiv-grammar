// The dice language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "dice/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      dice::DiceSharedServices>(
      argc, argv, "dice-lsp", &dice::register_lsp_services);
}
