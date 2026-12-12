// The rfc1960 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rfc1960/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rfc1960::Rfc1960SharedServices>(
      argc, argv, "rfc1960-lsp", &rfc1960::register_lsp_services);
}
