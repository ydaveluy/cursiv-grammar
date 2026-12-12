// The rfc822 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rfc822/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rfc822::Rfc822SharedServices>(
      argc, argv, "rfc822-lsp", &rfc822::register_lsp_services);
}
