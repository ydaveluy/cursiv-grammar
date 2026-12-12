// The wren language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "wren/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      wren::WrenSharedServices>(
      argc, argv, "wren-lsp", &wren::register_lsp_services);
}
