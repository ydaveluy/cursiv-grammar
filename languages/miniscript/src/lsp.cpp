// The miniscript language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "miniscript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      miniscript::MiniscriptSharedServices>(
      argc, argv, "miniscript-lsp", &miniscript::register_lsp_services);
}
