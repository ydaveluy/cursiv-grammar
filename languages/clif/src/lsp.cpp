// The clif language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "clif/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      clif::ClifSharedServices>(
      argc, argv, "clif-lsp", &clif::register_lsp_services);
}
