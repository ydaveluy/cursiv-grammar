// The muddb language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "muddb/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      muddb::MuddbSharedServices>(
      argc, argv, "muddb-lsp", &muddb::register_lsp_services);
}
