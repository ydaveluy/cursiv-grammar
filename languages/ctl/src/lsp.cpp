// The ctl language server. The editor starts it and talks to it
// over standard input and output.

#include "ctl/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<ctl::CtlSharedServices>(
      argc, argv, "ctl-lsp", &ctl::register_lsp_services);
}
