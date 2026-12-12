// The ada language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "ada/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      ada::AdaSharedServices>(
      argc, argv, "ada-lsp", &ada::register_lsp_services);
}
