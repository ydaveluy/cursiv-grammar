// The powerquery language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "powerquery/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      powerquery::PowerquerySharedServices>(
      argc, argv, "powerquery-lsp", &powerquery::register_lsp_services);
}
