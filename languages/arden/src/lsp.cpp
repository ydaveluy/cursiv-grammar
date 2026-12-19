// The arden language server. The editor starts it and talks to it
// over standard input and output.

#include "arden/LspModule.hpp"
#include "cursiv/runtime/LanguageServerMain.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<arden::ArdenSharedServices>(
      argc, argv, "arden-lsp", &arden::register_lsp_services);
}
