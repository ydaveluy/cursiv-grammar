// The cto language server. The editor starts it and talks to it
// over standard input and output.

#include "cto/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<cto::CtoSharedServices>(
      argc, argv, "cto-lsp", &cto::register_lsp_services);
}
