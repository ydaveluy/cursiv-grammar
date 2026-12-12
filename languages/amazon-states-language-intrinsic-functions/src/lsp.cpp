// The amazonstateslanguageintrinsicfunctions language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "amazonstateslanguageintrinsicfunctions/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      amazonstateslanguageintrinsicfunctions::AmazonStatesLanguageIntrinsicFunctionsSharedServices>(
      argc, argv, "amazonstateslanguageintrinsicfunctions-lsp", &amazonstateslanguageintrinsicfunctions::register_lsp_services);
}
