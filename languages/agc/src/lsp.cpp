// The agc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "agc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      agc::AgcSharedServices>(
      argc, argv, "agc-lsp", &agc::register_lsp_services);
}
