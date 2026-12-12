// The wktcrsv1 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "wktcrsv1/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      wktcrsv1::WktCrsV1SharedServices>(
      argc, argv, "wktcrsv1-lsp", &wktcrsv1::register_lsp_services);
}
