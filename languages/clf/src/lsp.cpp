// The clf language server. The editor starts it and talks to it
// over standard input and output.

#include "clf/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<clf::ClfSharedServices>(
      argc, argv, "clf-lsp", &clf::register_lsp_services);
}
