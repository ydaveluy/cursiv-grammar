// The sieve language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sieve/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sieve::SieveSharedServices>(
      argc, argv, "sieve-lsp", &sieve::register_lsp_services);
}
