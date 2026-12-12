// The iso8601 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "iso8601/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      iso8601::Iso8601SharedServices>(
      argc, argv, "iso8601-lsp", &iso8601::register_lsp_services);
}
