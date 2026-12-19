// The basic language server. The editor starts it and talks to it
// over standard input and output.

#include "basic/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<basic::BasicSharedServices>(
      argc, argv, "basic-lsp", &basic::register_lsp_services);
}
