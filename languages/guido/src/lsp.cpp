// The guido language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "guido/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      guido::GuidoSharedServices>(
      argc, argv, "guido-lsp", &guido::register_lsp_services);
}
