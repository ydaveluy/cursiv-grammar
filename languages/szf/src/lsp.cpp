// The szf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "szf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      szf::SzfSharedServices>(
      argc, argv, "szf-lsp", &szf::register_lsp_services);
}
