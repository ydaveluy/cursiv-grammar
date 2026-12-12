// The sparql language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sparql/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sparql::SparqlSharedServices>(
      argc, argv, "sparql-lsp", &sparql::register_lsp_services);
}
