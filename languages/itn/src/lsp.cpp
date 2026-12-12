// The itn language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "itn/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      itn::ItnSharedServices>(
      argc, argv, "itn-lsp", &itn::register_lsp_services);
}
