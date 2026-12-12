// The tiny language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "tiny/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      tiny::TinySharedServices>(
      argc, argv, "tiny-lsp", &tiny::register_lsp_services);
}
