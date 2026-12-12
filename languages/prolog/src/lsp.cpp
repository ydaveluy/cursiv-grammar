// The prolog language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "prolog/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      prolog::PrologSharedServices>(
      argc, argv, "prolog-lsp", &prolog::register_lsp_services);
}
