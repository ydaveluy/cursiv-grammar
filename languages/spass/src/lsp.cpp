// The spass language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "spass/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      spass::SpassSharedServices>(
      argc, argv, "spass-lsp", &spass::register_lsp_services);
}
