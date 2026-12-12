// The rexx language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rexx/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rexx::RexxSharedServices>(
      argc, argv, "rexx-lsp", &rexx::register_lsp_services);
}
