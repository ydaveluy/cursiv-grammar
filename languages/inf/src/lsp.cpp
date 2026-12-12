// The inf language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "inf/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      inf::InfSharedServices>(
      argc, argv, "inf-lsp", &inf::register_lsp_services);
}
