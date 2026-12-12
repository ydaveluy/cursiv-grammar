// The lolcode language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lolcode/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lolcode::LolcodeSharedServices>(
      argc, argv, "lolcode-lsp", &lolcode::register_lsp_services);
}
