// The rpn language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "rpn/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      rpn::RpnSharedServices>(
      argc, argv, "rpn-lsp", &rpn::register_lsp_services);
}
