// The clu language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "clu/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      clu::CluSharedServices>(
      argc, argv, "clu-lsp", &clu::register_lsp_services);
}
