// The javadoc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "javadoc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      javadoc::JavadocSharedServices>(
      argc, argv, "javadoc-lsp", &javadoc::register_lsp_services);
}
