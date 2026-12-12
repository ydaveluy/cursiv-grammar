// The flowmatic language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "flowmatic/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      flowmatic::FlowmaticSharedServices>(
      argc, argv, "flowmatic-lsp", &flowmatic::register_lsp_services);
}
