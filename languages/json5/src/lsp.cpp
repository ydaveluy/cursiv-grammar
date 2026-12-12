// The json5 language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "json5/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      json5::Json5SharedServices>(
      argc, argv, "json5-lsp", &json5::register_lsp_services);
}
