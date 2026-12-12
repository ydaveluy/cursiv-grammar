// The edn language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "edn/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      edn::EdnSharedServices>(
      argc, argv, "edn-lsp", &edn::register_lsp_services);
}
