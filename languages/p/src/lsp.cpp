// The p language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "p/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      p::PSharedServices>(
      argc, argv, "p-lsp", &p::register_lsp_services);
}
