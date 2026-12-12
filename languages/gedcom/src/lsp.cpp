// The gedcom language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "gedcom/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      gedcom::GedcomSharedServices>(
      argc, argv, "gedcom-lsp", &gedcom::register_lsp_services);
}
