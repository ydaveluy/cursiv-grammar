// The z language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "z/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      z::ZSharedServices>(
      argc, argv, "z-lsp", &z::register_lsp_services);
}
