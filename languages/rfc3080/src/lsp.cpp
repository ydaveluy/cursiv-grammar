// The rfc3080 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rfc3080/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rfc3080::Rfc3080SharedServices>(
      argc, argv, "rfc3080-lsp", &rfc3080::register_lsp_services);
}
