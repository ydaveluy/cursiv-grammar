// The kotlin language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "kotlin/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      kotlin::KotlinSharedServices>(
      argc, argv, "kotlin-lsp", &kotlin::register_lsp_services);
}
