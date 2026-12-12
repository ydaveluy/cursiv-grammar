// The oberon language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "oberon/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      oberon::OberonSharedServices>(
      argc, argv, "oberon-lsp", &oberon::register_lsp_services);
}
