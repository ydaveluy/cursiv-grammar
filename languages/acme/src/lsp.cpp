// The acme language server. The editor starts it and talks to it
// over standard input and output.

#include "acme/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<acme::AcmeSharedServices>(
      argc, argv, "acme-lsp", &acme::register_lsp_services);
}
