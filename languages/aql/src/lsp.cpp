// The aql language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "aql/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      aql::AqlSharedServices>(
      argc, argv, "aql-lsp", &aql::register_lsp_services);
}
