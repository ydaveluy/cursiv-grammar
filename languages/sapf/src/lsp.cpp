// The sapf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sapf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sapf::SapfSharedServices>(
      argc, argv, "sapf-lsp", &sapf::register_lsp_services);
}
