// The evmbytecode language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "evmbytecode/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      evmbytecode::EvmBytecodeSharedServices>(
      argc, argv, "evmbytecode-lsp", &evmbytecode::register_lsp_services);
}
