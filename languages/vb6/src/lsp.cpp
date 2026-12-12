// The vb6 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "vb6/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      vb6::Vb6SharedServices>(
      argc, argv, "vb6-lsp", &vb6::register_lsp_services);
}
