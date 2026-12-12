// The pegen language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pegen/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pegen::PegenSharedServices>(
      argc, argv, "pegen-lsp", &pegen::register_lsp_services);
}
