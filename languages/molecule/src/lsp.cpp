// The molecule language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "molecule/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      molecule::MoleculeSharedServices>(
      argc, argv, "molecule-lsp", &molecule::register_lsp_services);
}
