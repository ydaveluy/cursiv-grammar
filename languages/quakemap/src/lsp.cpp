// The quakemap language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "quakemap/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      quakemap::QuakemapSharedServices>(
      argc, argv, "quakemap-lsp", &quakemap::register_lsp_services);
}
