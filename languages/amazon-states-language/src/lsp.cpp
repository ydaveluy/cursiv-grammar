// The amazonstateslanguage language server. The editor starts it and talks to
// it over standard input and output.

#include "amazonstateslanguage/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      amazonstateslanguage::AmazonStatesLanguageSharedServices>(
      argc, argv, "amazonstateslanguage-lsp",
      &amazonstateslanguage::register_lsp_services);
}
