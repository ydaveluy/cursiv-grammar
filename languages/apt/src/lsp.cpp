// The apt language server. The editor starts it and talks to it
// over standard input and output.

#include "apt/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<apt::AptSharedServices>(
      argc, argv, "apt-lsp", &apt::register_lsp_services);
}
