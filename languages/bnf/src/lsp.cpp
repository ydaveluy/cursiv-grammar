// The bnf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "bnf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      bnf::BnfSharedServices>(
      argc, argv, "bnf-lsp", &bnf::register_lsp_services);
}
