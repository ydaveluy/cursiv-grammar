// The wln language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "wln/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      wln::WlnSharedServices>(
      argc, argv, "wln-lsp", &wln::register_lsp_services);
}
