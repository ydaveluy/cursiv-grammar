// The angelscript language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "angelscript/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      angelscript::AngelscriptSharedServices>(
      argc, argv, "angelscript-lsp", &angelscript::register_lsp_services);
}
