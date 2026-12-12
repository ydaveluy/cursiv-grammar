// The peoplecode language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "peoplecode/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      peoplecode::PeoplecodeSharedServices>(
      argc, argv, "peoplecode-lsp", &peoplecode::register_lsp_services);
}
