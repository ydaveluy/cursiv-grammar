// The wkt language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "wkt/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      wkt::WktSharedServices>(
      argc, argv, "wkt-lsp", &wkt::register_lsp_services);
}
