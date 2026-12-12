// The lpc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lpc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lpc::LpcSharedServices>(
      argc, argv, "lpc-lsp", &lpc::register_lsp_services);
}
