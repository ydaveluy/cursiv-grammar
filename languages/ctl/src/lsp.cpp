// The ctl language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "ctl/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      ctl::CtlSharedServices>(
      argc, argv, "ctl-lsp", &ctl::register_lsp_services);
}
