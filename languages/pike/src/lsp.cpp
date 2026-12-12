// The pike language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pike/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pike::PikeSharedServices>(
      argc, argv, "pike-lsp", &pike::register_lsp_services);
}
