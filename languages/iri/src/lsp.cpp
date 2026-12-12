// The iri language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "iri/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      iri::IriSharedServices>(
      argc, argv, "iri-lsp", &iri::register_lsp_services);
}
