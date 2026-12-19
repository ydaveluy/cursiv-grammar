// The algol60 language server. The editor starts it and talks to it
// over standard input and output.

#include "algol60/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<algol60::Algol60SharedServices>(
      argc, argv, "algol60-lsp", &algol60::register_lsp_services);
}
