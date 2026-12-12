// The r language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "r/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      r::RSharedServices>(
      argc, argv, "r-lsp", &r::register_lsp_services);
}
