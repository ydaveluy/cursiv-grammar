// The webidl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "webidl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      webidl::WebidlSharedServices>(
      argc, argv, "webidl-lsp", &webidl::register_lsp_services);
}
