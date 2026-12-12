// The ruleworks language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "ruleworks/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      ruleworks::RuleworksSharedServices>(
      argc, argv, "ruleworks-lsp", &ruleworks::register_lsp_services);
}
