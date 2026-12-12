// The llvmir language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "llvmir/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      llvmir::LlvmIrSharedServices>(
      argc, argv, "llvmir-lsp", &llvmir::register_lsp_services);
}
