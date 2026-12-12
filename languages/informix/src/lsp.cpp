// The informix language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "informix/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      informix::InformixSharedServices>(
      argc, argv, "informix-lsp", &informix::register_lsp_services);
}
