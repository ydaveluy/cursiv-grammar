// The pbm language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "pbm/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      pbm::PbmSharedServices>(
      argc, argv, "pbm-lsp", &pbm::register_lsp_services);
}
