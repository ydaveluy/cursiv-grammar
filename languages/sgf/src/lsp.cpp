// The sgf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sgf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sgf::SgfSharedServices>(
      argc, argv, "sgf-lsp", &sgf::register_lsp_services);
}
