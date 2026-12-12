// The stellaris language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "stellaris/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      stellaris::StellarisSharedServices>(
      argc, argv, "stellaris-lsp", &stellaris::register_lsp_services);
}
