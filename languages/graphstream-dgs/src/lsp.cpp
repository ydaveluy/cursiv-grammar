// The graphstreamdgs language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "graphstreamdgs/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      graphstreamdgs::GraphstreamDgsSharedServices>(
      argc, argv, "graphstreamdgs-lsp", &graphstreamdgs::register_lsp_services);
}
