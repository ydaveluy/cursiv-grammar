// The unrealangelscript language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "unrealangelscript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      unrealangelscript::UnrealAngelscriptSharedServices>(
      argc, argv, "unrealangelscript-lsp",
      &unrealangelscript::register_lsp_services);
}
