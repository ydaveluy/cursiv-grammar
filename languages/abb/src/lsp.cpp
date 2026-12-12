// The abb language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "abb/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      abb::AbbSharedServices>(
      argc, argv, "abb-lsp", &abb::register_lsp_services);
}
