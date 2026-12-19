// The clif language server. The editor starts it and talks to it
// over standard input and output.

#include "clif/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<clif::ClifSharedServices>(
      argc, argv, "clif-lsp", &clif::register_lsp_services);
}
