// The cql language server. The editor starts it and talks to it
// over standard input and output.

#include "cql/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<cql::CqlSharedServices>(
      argc, argv, "cql-lsp", &cql::register_lsp_services);
}
