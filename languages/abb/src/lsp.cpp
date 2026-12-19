// The abb language server. The editor starts it and talks to it
// over standard input and output.

#include "abb/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<abb::AbbSharedServices>(
      argc, argv, "abb-lsp", &abb::register_lsp_services);
}
