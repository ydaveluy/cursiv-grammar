// The gff3 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "gff3/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      gff3::Gff3SharedServices>(
      argc, argv, "gff3-lsp", &gff3::register_lsp_services);
}
