// The antlr language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "antlr/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      antlr::AntlrSharedServices>(
      argc, argv, "antlr-lsp", &antlr::register_lsp_services);
}
