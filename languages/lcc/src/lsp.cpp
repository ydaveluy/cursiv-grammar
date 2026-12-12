// The lcc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lcc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lcc::LccSharedServices>(
      argc, argv, "lcc-lsp", &lcc::register_lsp_services);
}
