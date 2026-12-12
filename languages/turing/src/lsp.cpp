// The turing language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "turing/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      turing::TuringSharedServices>(
      argc, argv, "turing-lsp", &turing::register_lsp_services);
}
