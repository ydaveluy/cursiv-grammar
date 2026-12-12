// The v language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "v/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      v::VSharedServices>(
      argc, argv, "v-lsp", &v::register_lsp_services);
}
