// The bicep language server. The editor starts it and talks to it
// over standard input and output.

#include "bicep/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<bicep::BicepSharedServices>(
      argc, argv, "bicep-lsp", &bicep::register_lsp_services);
}
