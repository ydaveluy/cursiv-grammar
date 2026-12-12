// The fusiontables language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "fusiontables/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      fusiontables::FusionTablesSharedServices>(
      argc, argv, "fusiontables-lsp", &fusiontables::register_lsp_services);
}
