// The tsv language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "tsv/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      tsv::TsvSharedServices>(
      argc, argv, "tsv-lsp", &tsv::register_lsp_services);
}
