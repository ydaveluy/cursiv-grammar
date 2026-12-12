// The fol language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "fol/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      fol::FolSharedServices>(
      argc, argv, "fol-lsp", &fol::register_lsp_services);
}
