// The suokif language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "suokif/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      suokif::SuokifSharedServices>(
      argc, argv, "suokif-lsp", &suokif::register_lsp_services);
}
