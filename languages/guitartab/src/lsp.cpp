// The guitartab language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "guitartab/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      guitartab::GuitartabSharedServices>(
      argc, argv, "guitartab-lsp", &guitartab::register_lsp_services);
}
