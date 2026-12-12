// The javacc language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "javacc/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      javacc::JavaccSharedServices>(
      argc, argv, "javacc-lsp", &javacc::register_lsp_services);
}
