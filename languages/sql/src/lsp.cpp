// The sqlite language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "sqlite/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      sqlite::SqliteSharedServices>(
      argc, argv, "sqlite-lsp", &sqlite::register_lsp_services);
}
