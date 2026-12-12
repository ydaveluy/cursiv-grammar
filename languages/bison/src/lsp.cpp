// The bison language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "bison/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      bison::BisonSharedServices>(
      argc, argv, "bison-lsp", &bison::register_lsp_services);
}
