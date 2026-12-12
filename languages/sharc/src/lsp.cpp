// The sharc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sharc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sharc::SharcSharedServices>(
      argc, argv, "sharc-lsp", &sharc::register_lsp_services);
}
