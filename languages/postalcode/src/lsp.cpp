// The postalcode language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "postalcode/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      postalcode::PostalcodeSharedServices>(
      argc, argv, "postalcode-lsp", &postalcode::register_lsp_services);
}
