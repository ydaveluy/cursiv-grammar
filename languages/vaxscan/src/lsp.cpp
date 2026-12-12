// The vaxscan language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "vaxscan/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      vaxscan::VaxscanSharedServices>(
      argc, argv, "vaxscan-lsp", &vaxscan::register_lsp_services);
}
