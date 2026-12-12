// The graphemes language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "graphemes/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      graphemes::GraphemesSharedServices>(
      argc, argv, "graphemes-lsp", &graphemes::register_lsp_services);
}
