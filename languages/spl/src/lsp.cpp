// The spl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "spl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      spl::SplSharedServices>(
      argc, argv, "spl-lsp", &spl::register_lsp_services);
}
