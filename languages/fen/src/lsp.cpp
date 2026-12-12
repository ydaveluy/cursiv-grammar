// The fen language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "fen/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      fen::FenSharedServices>(
      argc, argv, "fen-lsp", &fen::register_lsp_services);
}
