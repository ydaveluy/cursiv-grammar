// The newick language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "newick/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      newick::NewickSharedServices>(
      argc, argv, "newick-lsp", &newick::register_lsp_services);
}
