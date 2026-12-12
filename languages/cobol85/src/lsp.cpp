// The cobol85 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "cobol85/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      cobol85::Cobol85SharedServices>(
      argc, argv, "cobol85-lsp", &cobol85::register_lsp_services);
}
