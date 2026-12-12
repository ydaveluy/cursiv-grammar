// The moo language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "moo/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      moo::MooSharedServices>(
      argc, argv, "moo-lsp", &moo::register_lsp_services);
}
