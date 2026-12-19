// The restructuredtext language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "restructuredtext/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      restructuredtext::RestructuredtextSharedServices>(
      argc, argv, "restructuredtext-lsp",
      &restructuredtext::register_lsp_services);
}
