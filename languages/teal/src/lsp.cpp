// The teal language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "teal/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      teal::TealSharedServices>(
      argc, argv, "teal-lsp", &teal::register_lsp_services);
}
