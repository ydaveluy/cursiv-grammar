// The telephone language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "telephone/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      telephone::TelephoneSharedServices>(
      argc, argv, "telephone-lsp", &telephone::register_lsp_services);
}
