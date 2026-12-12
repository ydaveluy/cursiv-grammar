// The pdn language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pdn/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pdn::PdnSharedServices>(
      argc, argv, "pdn-lsp", &pdn::register_lsp_services);
}
