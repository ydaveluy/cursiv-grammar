// The pii language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pii/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pii::PiiSharedServices>(
      argc, argv, "pii-lsp", &pii::register_lsp_services);
}
