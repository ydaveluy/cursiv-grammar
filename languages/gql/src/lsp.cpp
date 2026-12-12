// The gql language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "gql/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      gql::GqlSharedServices>(
      argc, argv, "gql-lsp", &gql::register_lsp_services);
}
