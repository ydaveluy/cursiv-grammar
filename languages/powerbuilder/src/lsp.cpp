// The powerbuilder language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "powerbuilder/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      powerbuilder::PowerbuilderSharedServices>(
      argc, argv, "powerbuilder-lsp", &powerbuilder::register_lsp_services);
}
