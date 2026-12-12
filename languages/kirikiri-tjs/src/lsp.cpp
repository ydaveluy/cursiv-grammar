// The kirikiritjs language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "kirikiritjs/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      kirikiritjs::KirikiriTjsSharedServices>(
      argc, argv, "kirikiritjs-lsp", &kirikiritjs::register_lsp_services);
}
