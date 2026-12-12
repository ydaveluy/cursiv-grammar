// The scss language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "scss/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      scss::ScssSharedServices>(
      argc, argv, "scss-lsp", &scss::register_lsp_services);
}
