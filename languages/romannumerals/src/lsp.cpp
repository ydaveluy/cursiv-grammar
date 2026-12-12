// The romannumerals language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "romannumerals/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      romannumerals::RomannumeralsSharedServices>(
      argc, argv, "romannumerals-lsp", &romannumerals::register_lsp_services);
}
