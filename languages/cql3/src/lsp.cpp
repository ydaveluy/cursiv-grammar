// The cql3 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "cql3/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      cql3::Cql3SharedServices>(
      argc, argv, "cql3-lsp", &cql3::register_lsp_services);
}
