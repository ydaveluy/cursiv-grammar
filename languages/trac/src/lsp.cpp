// The trac language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "trac/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      trac::TracSharedServices>(
      argc, argv, "trac-lsp", &trac::register_lsp_services);
}
