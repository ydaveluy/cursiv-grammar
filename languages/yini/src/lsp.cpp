// The yini language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "yini/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      yini::YiniSharedServices>(
      argc, argv, "yini-lsp", &yini::register_lsp_services);
}
