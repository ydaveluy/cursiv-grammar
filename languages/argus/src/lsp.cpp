// The argus language server. The editor starts it and talks to it
// over standard input and output.

#include "argus/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<argus::ArgusSharedServices>(
      argc, argv, "argus-lsp", &argus::register_lsp_services);
}
