// The cayenne language server. The editor starts it and talks to it
// over standard input and output.

#include "cayenne/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<cayenne::CayenneSharedServices>(
      argc, argv, "cayenne-lsp", &cayenne::register_lsp_services);
}
