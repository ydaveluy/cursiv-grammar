// The joss language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "joss/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      joss::JossSharedServices>(
      argc, argv, "joss-lsp", &joss::register_lsp_services);
}
