// The snobol language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "snobol/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      snobol::SnobolSharedServices>(
      argc, argv, "snobol-lsp", &snobol::register_lsp_services);
}
