// The d2 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "d2/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      d2::D2SharedServices>(
      argc, argv, "d2-lsp", &d2::register_lsp_services);
}
