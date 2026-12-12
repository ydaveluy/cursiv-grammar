// The rfc1035 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rfc1035/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rfc1035::Rfc1035SharedServices>(
      argc, argv, "rfc1035-lsp", &rfc1035::register_lsp_services);
}
