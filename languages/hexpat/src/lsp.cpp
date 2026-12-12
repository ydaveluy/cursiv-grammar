// The hexpat language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "hexpat/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      hexpat::HexpatSharedServices>(
      argc, argv, "hexpat-lsp", &hexpat::register_lsp_services);
}
