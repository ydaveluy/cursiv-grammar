// The sexpression language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sexpression/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sexpression::SexpressionSharedServices>(
      argc, argv, "sexpression-lsp", &sexpression::register_lsp_services);
}
