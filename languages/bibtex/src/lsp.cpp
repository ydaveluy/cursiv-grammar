// The bibtex language server. The editor starts it and talks to it
// over standard input and output.

#include "bibtex/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<bibtex::BibtexSharedServices>(
      argc, argv, "bibtex-lsp", &bibtex::register_lsp_services);
}
