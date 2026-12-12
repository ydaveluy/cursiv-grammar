// The java language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "java/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      java::JavaSharedServices>(
      argc, argv, "java-lsp", &java::register_lsp_services);
}
