// The alloy language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "alloy/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      alloy::AlloySharedServices>(
      argc, argv, "alloy-lsp", &alloy::register_lsp_services);
}
