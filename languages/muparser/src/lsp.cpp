// The muparser language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "muparser/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      muparser::MuparserSharedServices>(
      argc, argv, "muparser-lsp", &muparser::register_lsp_services);
}
