// The graphql language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "graphql/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      graphql::GraphqlSharedServices>(
      argc, argv, "graphql-lsp", &graphql::register_lsp_services);
}
