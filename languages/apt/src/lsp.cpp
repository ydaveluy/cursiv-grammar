// The apt language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "apt/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      apt::AptSharedServices>(
      argc, argv, "apt-lsp", &apt::register_lsp_services);
}
