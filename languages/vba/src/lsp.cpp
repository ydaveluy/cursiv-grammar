// The vba language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "vba/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      vba::VbaSharedServices>(
      argc, argv, "vba-lsp", &vba::register_lsp_services);
}
