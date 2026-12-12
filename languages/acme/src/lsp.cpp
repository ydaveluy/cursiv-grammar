// The acme language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "acme/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      acme::AcmeSharedServices>(
      argc, argv, "acme-lsp", &acme::register_lsp_services);
}
