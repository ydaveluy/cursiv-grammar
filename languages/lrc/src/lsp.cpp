// The lrc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lrc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lrc::LrcSharedServices>(
      argc, argv, "lrc-lsp", &lrc::register_lsp_services);
}
