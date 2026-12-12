// The wavefront language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "wavefront/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      wavefront::WavefrontSharedServices>(
      argc, argv, "wavefront-lsp", &wavefront::register_lsp_services);
}
