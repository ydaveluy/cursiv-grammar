// The bibcode language server. The editor starts it and talks to it
// over standard input and output.

#include "bibcode/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<bibcode::BibcodeSharedServices>(
      argc, argv, "bibcode-lsp", &bibcode::register_lsp_services);
}
