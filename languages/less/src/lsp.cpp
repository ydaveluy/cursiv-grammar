// The less language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "less/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      less::LessSharedServices>(
      argc, argv, "less-lsp", &less::register_lsp_services);
}
