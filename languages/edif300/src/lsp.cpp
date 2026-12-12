// The edif300 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "edif300/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      edif300::Edif300SharedServices>(
      argc, argv, "edif300-lsp", &edif300::register_lsp_services);
}
