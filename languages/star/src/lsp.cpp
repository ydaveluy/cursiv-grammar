// The star language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "star/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      star::StarSharedServices>(
      argc, argv, "star-lsp", &star::register_lsp_services);
}
