// The modula2pim4 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "modula2pim4/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      modula2pim4::Modula2pim4SharedServices>(
      argc, argv, "modula2pim4-lsp", &modula2pim4::register_lsp_services);
}
