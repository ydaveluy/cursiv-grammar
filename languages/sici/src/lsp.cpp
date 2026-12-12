// The sici language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sici/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sici::SiciSharedServices>(
      argc, argv, "sici-lsp", &sici::register_lsp_services);
}
