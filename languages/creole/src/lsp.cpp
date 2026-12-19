// The creole language server. The editor starts it and talks to it
// over standard input and output.

#include "creole/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<creole::CreoleSharedServices>(
      argc, argv, "creole-lsp", &creole::register_lsp_services);
}
