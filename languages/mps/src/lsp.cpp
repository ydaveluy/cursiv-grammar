// The mps language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "mps/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      mps::MpsSharedServices>(
      argc, argv, "mps-lsp", &mps::register_lsp_services);
}
