// The typescript language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "typescript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      typescript::TypeScriptSharedServices>(
      argc, argv, "typescript-lsp", &typescript::register_lsp_services);
}
