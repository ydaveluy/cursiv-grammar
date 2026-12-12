// The redcode language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "redcode/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      redcode::RedcodeSharedServices>(
      argc, argv, "redcode-lsp", &redcode::register_lsp_services);
}
