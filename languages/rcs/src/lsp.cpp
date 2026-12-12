// The rcs language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rcs/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rcs::RcsSharedServices>(
      argc, argv, "rcs-lsp", &rcs::register_lsp_services);
}
